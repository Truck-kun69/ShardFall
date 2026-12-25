#include "World/SFEffects.h"

#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"
#include "World/SFRegistry.h"
#include "World/SFShapes.h"

ASFFlash::ASFFlash()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetCastShadows(false);
	Light->SetIntensity(0.f);
}

void ASFFlash::SetupBurst(float InRadius, const FLinearColor& Color, float InSeconds)
{
	Radius = InRadius;
	Seconds = InSeconds;
	Shape = SFShapes::Add(this, RootComponent, ESFShape::Sphere, FVector::ZeroVector, FVector(10.0), Color);
	Shape->SetCastShadow(false);
	Light->SetLightColor(Color);
	Light->SetAttenuationRadius(InRadius * 3.f);
	Light->SetIntensity(20000.f);
	SetLifeSpan(InSeconds);
}

void ASFFlash::SetupBeam(const FVector& From, const FVector& To, float Width, const FLinearColor& Color, float InSeconds)
{
	bBeam = true;
	Radius = Width;
	Seconds = InSeconds;
	SetActorLocationAndRotation(From, (To - From).Rotation());
	const float Length = FVector::Dist(From, To);
	Shape = SFShapes::Add(this, RootComponent, ESFShape::Cube, FVector(Length * 0.5, 0.0, 0.0), FVector(Length, Width, Width), Color);
	Shape->SetCastShadow(false);
	Light->SetLightColor(Color);
	Light->SetAttenuationRadius(450.f);
	Light->SetIntensity(4000.f);
	SetLifeSpan(InSeconds);
}

void ASFFlash::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float Alpha = FMath::Clamp(Age / FMath::Max(0.01f, Seconds), 0.f, 1.f);
	Light->SetIntensity((bBeam ? 4000.f : 20000.f) * (1.f - Alpha));
	if (Shape && !bBeam)
	{
		// Swell quickly, then collapse. The material can't fade, so size does the work.
		const float Size = Radius * 2.f * (Alpha < 0.35f ? Alpha / 0.35f : 1.f - (Alpha - 0.35f) / 0.65f);
		Shape->SetRelativeScale3D(FVector(FMath::Max(0.01f, Size / 100.f)));
	}
}

namespace SFEffects
{
	namespace
	{
		constexpr int32 SampleRate = 22050;

		/** A sound described as a falling tone plus noise. */
		struct FRecipe
		{
			float Seconds;
			float StartHz;
			float EndHz;
			float Tone;
			float Noise;
			float Decay;
		};

		const FRecipe& RecipeFor(ESFSound Sound)
		{
			static const FRecipe Table[] = {
				{ 0.14f, 420.f, 90.f, 0.45f, 0.75f, 30.f },	// Shot
				{ 0.34f, 240.f, 45.f, 0.65f, 0.85f, 14.f },	// HeavyShot
				{ 0.95f, 110.f, 28.f, 0.75f, 0.90f, 5.f },	// Explosion
				{ 0.05f, 1300.f, 900.f, 0.40f, 0.10f, 60.f },	// Hit
				{ 0.11f, 1900.f, 2500.f, 0.45f, 0.00f, 28.f },	// Crit
				{ 0.16f, 620.f, 1240.f, 0.35f, 0.00f, 14.f },	// Pickup
				{ 0.04f, 900.f, 500.f, 0.20f, 0.25f, 80.f },	// Dry
				{ 0.12f, 300.f, 700.f, 0.20f, 0.35f, 26.f },	// Reload
				{ 0.80f, 880.f, 1320.f, 0.55f, 0.00f, 2.f },	// Alarm
				{ 1.40f, 70.f, 210.f, 0.70f, 0.08f, 1.6f },	// Gate
				{ 0.50f, 85.f, 32.f, 0.90f, 0.40f, 9.f },	// Stomp
				{ 0.45f, 440.f, 880.f, 0.30f, 0.00f, 6.f },	// Heal
				{ 0.40f, 2400.f, 180.f, 0.40f, 0.45f, 9.f },	// Zap
				{ 0.18f, 180.f, 90.f, 0.60f, 0.40f, 18.f },	// Hurt
				{ 0.25f, 240.f, 180.f, 0.10f, 0.40f, 10.f },	// Search
			};
			static_assert(UE_ARRAY_COUNT(Table) == static_cast<int32>(ESFSound::Count), "one recipe per sound");
			return Table[static_cast<int32>(Sound)];
		}

		TArray<uint8> Synthesize(const FRecipe& Recipe)
		{
			const int32 Samples = FMath::CeilToInt(Recipe.Seconds * SampleRate);
			TArray<uint8> Bytes;
			Bytes.SetNumUninitialized(Samples * 2);
			FRandomStream Random(1234);
			float Phase = 0.f;
			float Smooth = 0.f;
			for (int32 Index = 0; Index < Samples; ++Index)
			{
				const float Time = static_cast<float>(Index) / SampleRate;
				const float Alpha = Time / Recipe.Seconds;
				Phase += 2.f * UE_PI * FMath::Lerp(Recipe.StartHz, Recipe.EndHz, Alpha) / SampleRate;
				Smooth = FMath::Lerp(Smooth, Random.FRandRange(-1.f, 1.f), 0.45f);
				// A short fade at both ends avoids clicks.
				const float Edge = FMath::Min(1.f, FMath::Min(Time, Recipe.Seconds - Time) * 400.f);
				const float Value = (FMath::Sin(Phase) * Recipe.Tone + Smooth * Recipe.Noise) * FMath::Exp(-Recipe.Decay * Time) * Edge;
				const int16 Sample = static_cast<int16>(FMath::Clamp(Value, -1.f, 1.f) * 30000.f);
				Bytes[Index * 2] = static_cast<uint8>(Sample & 0xFF);
				Bytes[Index * 2 + 1] = static_cast<uint8>((Sample >> 8) & 0xFF);
			}
			return Bytes;
		}

		void Play(UWorld* World, ESFSound Sound, const FVector* Location, float Volume, float Pitch)
		{
			USFRegistry* Registry = USFRegistry::Get(World);
			if (!Registry || World->GetNetMode() == NM_DedicatedServer)
			{
				return;
			}
			static TMap<uint8, TArray<uint8>> Cache;
			TArray<uint8>& Bytes = Cache.FindOrAdd(static_cast<uint8>(Sound));
			const FRecipe& Recipe = RecipeFor(Sound);
			if (Bytes.Num() == 0)
			{
				Bytes = Synthesize(Recipe);
			}

			USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(Registry);
			Wave->SetSampleRate(SampleRate);
			Wave->NumChannels = 1;
			Wave->Duration = Recipe.Seconds;
			Wave->bLooping = false;
			Wave->QueueAudio(Bytes.GetData(), Bytes.Num());

			UAudioComponent* Audio = nullptr;
			if (Location)
			{
				if (!Registry->Attenuation)
				{
					Registry->Attenuation = NewObject<USoundAttenuation>(Registry);
					Registry->Attenuation->Attenuation.AttenuationShapeExtents = FVector(500.0, 0.0, 0.0);
					Registry->Attenuation->Attenuation.FalloffDistance = 7000.f;
				}
				Audio = UGameplayStatics::SpawnSoundAtLocation(World, Wave, *Location, FRotator::ZeroRotator, Volume, Pitch, 0.f, Registry->Attenuation);
			}
			else
			{
				Audio = UGameplayStatics::SpawnSound2D(World, Wave, Volume, Pitch);
			}
			if (Audio)
			{
				// A procedural wave never ends by itself, so stop it when its data runs out.
				FTimerHandle Handle;
				World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(Audio, [Audio]() { Audio->Stop(); }), Recipe.Seconds / Pitch + 0.15f, false);
			}
		}
	}

	void Burst(UWorld* World, const FVector& Location, float Radius, const FLinearColor& Color, float Seconds)
	{
		if (World && World->GetNetMode() != NM_DedicatedServer)
		{
			if (ASFFlash* Flash = World->SpawnActor<ASFFlash>(Location, FRotator::ZeroRotator))
			{
				Flash->SetupBurst(Radius, Color, Seconds);
			}
		}
	}

	void Beam(UWorld* World, const FVector& From, const FVector& To, float Width, const FLinearColor& Color, float Seconds)
	{
		if (World && World->GetNetMode() != NM_DedicatedServer)
		{
			if (ASFFlash* Flash = World->SpawnActor<ASFFlash>(From, FRotator::ZeroRotator))
			{
				Flash->SetupBeam(From, To, Width, Color, Seconds);
			}
		}
	}

	void PlayAt(UWorld* World, ESFSound Sound, const FVector& Location, float Volume, float Pitch)
	{
		Play(World, Sound, &Location, Volume, Pitch);
	}

	void PlayFlat(UWorld* World, ESFSound Sound, float Volume, float Pitch)
	{
		Play(World, Sound, nullptr, Volume, Pitch);
	}

	void ShowCue(UWorld* World, ESFCue Cue, const FVector& Location, float Radius)
	{
		const float Pitch = FMath::FRandRange(0.94f, 1.06f);
		switch (Cue)
		{
		case ESFCue::Explosion:
			Burst(World, Location, Radius, FLinearColor(1.f, 0.55f, 0.15f), 0.35f);
			PlayAt(World, ESFSound::Explosion, Location, 1.f, Pitch);
			break;
		case ESFCue::Shock:
			Burst(World, Location, Radius, FLinearColor(0.35f, 0.7f, 1.f), 0.4f);
			PlayAt(World, ESFSound::Zap, Location, 1.f, Pitch);
			break;
		case ESFCue::Fire:
			Burst(World, Location, Radius, FLinearColor(1.f, 0.35f, 0.05f), 0.3f);
			PlayAt(World, ESFSound::Explosion, Location, 0.6f, 1.5f * Pitch);
			break;
		case ESFCue::Smoke:
			PlayAt(World, ESFSound::Search, Location, 1.f, 0.6f);
			break;
		case ESFCue::Alarm:
			Burst(World, Location, Radius, FLinearColor(1.f, 0.85f, 0.2f), 0.5f);
			PlayAt(World, ESFSound::Alarm, Location, 1.f, Pitch);
			break;
		case ESFCue::Stomp:
			Burst(World, Location, Radius, FLinearColor(0.35f, 0.3f, 0.22f), 0.3f);
			PlayAt(World, ESFSound::Stomp, Location, 1.f, Pitch);
			break;
		case ESFCue::MachineDown:
			Burst(World, Location, Radius, FLinearColor(0.7f, 0.9f, 1.f), 0.3f);
			PlayAt(World, ESFSound::Explosion, Location, 0.7f, 1.8f * Pitch);
			break;
		case ESFCue::GateCalled:
			PlayAt(World, ESFSound::Gate, Location, 1.f, 1.f);
			break;
		case ESFCue::GateOpen:
			Burst(World, Location, Radius, FLinearColor(0.9f, 0.95f, 1.f), 0.6f);
			PlayAt(World, ESFSound::Gate, Location, 1.f, 1.5f);
			break;
		case ESFCue::Heal:
			PlayAt(World, ESFSound::Heal, Location, 0.8f, Pitch);
			break;
		case ESFCue::Pickup:
			PlayAt(World, ESFSound::Pickup, Location, 0.5f, Pitch);
			break;
		case ESFCue::Search:
			PlayAt(World, ESFSound::Search, Location, 0.8f, Pitch);
			break;
		case ESFCue::Zap:
			PlayAt(World, ESFSound::Zap, Location, 0.8f, Pitch);
			break;
		}
	}
}
