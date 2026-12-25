#include "World/SFRegistry.h"

#include "Engine/World.h"
#include "Machines/SFMachine.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/SFDelver.h"
#include "Player/SFHealthComponent.h"
#include "Sound/SoundAttenuation.h"
#include "World/SFField.h"

USFRegistry* USFRegistry::Get(const UObject* Context)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	return World ? World->GetSubsystem<USFRegistry>() : nullptr;
}

bool USFRegistry::CanSee(const FVector& From, const FVector& To) const
{
	for (const TWeakObjectPtr<ASFField>& Field : Fields)
	{
		if (Field.IsValid() && Field->Kind == ESFFieldKind::Smoke
			&& FMath::PointDistToSegment(Field->GetActorLocation(), From, To) < Field->Radius)
		{
			return false;
		}
	}
	return !GetWorld()->LineTraceTestByObjectType(From, To, FCollisionObjectQueryParams(ECC_WorldStatic));
}

void USFRegistry::Noise(const FVector& Location, float Radius)
{
	for (const TWeakObjectPtr<ASFMachine>& Machine : Machines)
	{
		if (Machine.IsValid() && FVector::Dist(Machine->GetActorLocation(), Location) < Radius)
		{
			Machine->HearNoise(Location);
		}
	}
}

void USFRegistry::Blast(const FVector& Center, float Radius, float Damage, AActor* Causer, bool bHurtDelvers, bool bHurtMachines, float StunSeconds)
{
	// Lift the origin a little so a blast on the ground isn't blocked by the ground.
	const FVector Origin = Center + FVector(0.0, 0.0, 40.0);
	const auto Strength = [&](const AActor& Target)
	{
		// Measure to the edge of the target, so big machines aren't immune to small blasts.
		const float Distance = FMath::Max(0.0, FVector::Dist(Target.GetActorLocation(), Origin) - Target.GetSimpleCollisionRadius());
		if (Distance > Radius || !CanSee(Origin, Target.GetActorLocation()))
		{
			return 0.f;
		}
		return 1.f - 0.6f * Distance / FMath::Max(1.f, Radius);
	};

	// Copies, because dying removes things from the lists.
	if (bHurtMachines)
	{
		const TArray<TWeakObjectPtr<ASFMachine>> Targets = Machines;
		for (const TWeakObjectPtr<ASFMachine>& Machine : Targets)
		{
			const float Scale = Machine.IsValid() ? Strength(*Machine) : 0.f;
			if (Scale > 0.f)
			{
				if (StunSeconds > 0.f)
				{
					Machine->Stun(StunSeconds);
				}
				Machine->Health->Hurt(Damage * Scale, Causer, Center);
			}
		}
	}
	if (bHurtDelvers)
	{
		const TArray<TWeakObjectPtr<ASFDelver>> Targets = Delvers;
		for (const TWeakObjectPtr<ASFDelver>& Delver : Targets)
		{
			const float Scale = Delver.IsValid() ? Strength(*Delver) : 0.f;
			if (Scale > 0.f)
			{
				Delver->Health->Hurt(Damage * Scale, Causer, Center);
			}
		}
	}
}
