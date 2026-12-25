#include "World/SFGate.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Player/SFDelver.h"
#include "Player/SFInventoryComponent.h"
#include "World/SFGameMode.h"
#include "World/SFGameState.h"
#include "World/SFRegistry.h"
#include "World/SFShapes.h"

ASFGate::ASFGate()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(RootComponent);
	Glow->SetRelativeLocation(FVector(0.0, 0.0, 260.0));
	Glow->SetCastShadows(false);
	Glow->SetAttenuationRadius(1500.f);
}

void ASFGate::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASFGate, Kind);
	DOREPLIFETIME(ASFGate, GateState);
	DOREPLIFETIME(ASFGate, StateEndsAt);
}

void ASFGate::BeginPlay()
{
	Super::BeginPlay();
	Logic.Kind = Kind;
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Interactables.Add(this);
	}

	const FLinearColor Color = GateColor();
	SFShapes::Add(this, RootComponent, ESFShape::Cylinder, FVector(0.0, 0.0, 2.0), FVector(EscapeRadius * 2.f, EscapeRadius * 2.f, 6.0), FLinearColor(0.1f, 0.1f, 0.12f));
	SFShapes::Add(this, RootComponent, ESFShape::Cylinder, FVector(0.0, 0.0, 45.0), FVector(70.0, 70.0, 90.0), Color * 0.5f, ESFCollision::Solid, FRotator::ZeroRotator, TEXT("Dais"))->SetNetAddressable();
	for (int32 Index = 0; Index < 8; ++Index)
	{
		const float Angle = FMath::DegreesToRadians(Index * 45.f);
		const FVector Spot(FMath::Cos(Angle) * EscapeRadius, FMath::Sin(Angle) * EscapeRadius, 90.f);
		Ring.Add(SFShapes::Add(this, RootComponent, ESFShape::Cone, Spot, FVector(55.0, 55.0, 220.0), Color * 0.35f));
	}
	// A thin pillar of light you can find from across the valley.
	Beacon = SFShapes::Add(this, RootComponent, ESFShape::Cylinder, FVector(0.0, 0.0, 3000.0), FVector(14.0, 14.0, 6000.0), Color);
	Beacon->SetCastShadow(false);
	Glow->SetLightColor(Color);
}

void ASFGate::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Interactables.Remove(this);
	}
	Super::EndPlay(EndPlayReason);
}

FString ASFGate::GateName() const
{
	return Kind == ESFGateKind::Rift ? TEXT("Crimson Rift") : TEXT("Sanctuary Gate");
}

FLinearColor ASFGate::GateColor() const
{
	return Kind == ESFGateKind::Rift ? FLinearColor(1.f, 0.08f, 0.16f) : FLinearColor(1.f, 0.82f, 0.35f);
}

FString ASFGate::StatusText() const
{
	const ASFGameState* State = ASFGameState::Get(this);
	const int32 Seconds = State ? FMath::Max(0, FMath::CeilToInt(static_cast<float>(StateEndsAt - State->GetServerWorldTimeSeconds()))) : 0;
	switch (GateState)
	{
	case ESFGateState::Charging: return FString::Printf(TEXT("opens in %d"), Seconds);
	case ESFGateState::Open: return FString::Printf(TEXT("OPEN %d"), Seconds);
	case ESFGateState::Cooldown: return FString::Printf(TEXT("resting %d"), Seconds);
	default: return FString();
	}
}

bool ASFGate::CanInteract(const ASFDelver& Who) const
{
	return !Who.bDowned && GateState == ESFGateState::Idle;
}

FString ASFGate::Prompt(const ASFDelver& Who) const
{
	if (Kind == ESFGateKind::Rift)
	{
		return Who.Inventory->Count(TEXT("key_rift")) > 0 ? TEXT("Open the Crimson Rift (uses a Rift Key)") : TEXT("Crimson Rift (needs a Rift Key)");
	}
	return TEXT("Call the Sanctuary Gate (loud)");
}

void ASFGate::Interact(ASFDelver& Who)
{
	if (Kind == ESFGateKind::Rift && !Who.Inventory->Spend(TEXT("key_rift"), 1))
	{
		return;
	}
	if (Logic.Call())
	{
		GateState = Logic.State;
		StateEndsAt = GetWorld()->GetTimeSeconds() + Logic.TimeLeft;
		NextHum = 0.f;
		ASFGameState::PlayCue(this, ESFCue::GateCalled, GetActorLocation(), 0.f);
		if (ASFGameMode* Mode = GetWorld()->GetAuthGameMode<ASFGameMode>())
		{
			Mode->OnGateCalled(*this);
		}
	}
}

void ASFGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		ServerTick(DeltaSeconds);
	}

	// The ring turns faster as the gate wakes up.
	const float Speed = GateState == ESFGateState::Open ? 220.f : GateState == ESFGateState::Charging ? 80.f : 8.f;
	const float Lift = GateState == ESFGateState::Open ? 160.f : 90.f;
	for (const TObjectPtr<UStaticMeshComponent>& Piece : Ring)
	{
		FVector Spot = FRotator(0.f, Speed * DeltaSeconds, 0.f).RotateVector(Piece->GetRelativeLocation());
		Spot.Z = FMath::FInterpTo(static_cast<float>(Spot.Z), Lift, DeltaSeconds, 2.f);
		Piece->SetRelativeLocation(Spot);
	}
	const bool bAwake = GateState == ESFGateState::Open || GateState == ESFGateState::Charging;
	Glow->SetIntensity(bAwake ? 60000.f : 9000.f);
	if (Beacon)
	{
		const float Width = GateState == ESFGateState::Open ? 0.9f : bAwake ? 0.4f : 0.14f;
		Beacon->SetRelativeScale3D(FVector(Width, Width, 60.f));
	}
}

void ASFGate::ServerTick(float DeltaSeconds)
{
	if (Logic.Advance(DeltaSeconds))
	{
		GateState = Logic.State;
		StateEndsAt = GetWorld()->GetTimeSeconds() + Logic.TimeLeft;
		if (GateState == ESFGateState::Open)
		{
			ASFGameState::PlayCue(this, ESFCue::GateOpen, GetActorLocation() + FVector(0.0, 0.0, 200.0), 500.f);
			ASFGameState::Announce(this, GateName() + TEXT(" is open"));
		}
	}

	USFRegistry* Registry = USFRegistry::Get(this);
	if (!Registry)
	{
		return;
	}
	if (GateState == ESFGateState::Charging)
	{
		NextHum -= DeltaSeconds;
		if (NextHum <= 0.f)
		{
			NextHum = 4.f;
			Registry->Noise(GetActorLocation(), Kind == ESFGateKind::Rift ? 1500.f : 6500.f);
			ASFGameState::PlayCue(this, ESFCue::GateCalled, GetActorLocation(), 0.f);
		}
	}

	ASFGameMode* Mode = GetWorld()->GetAuthGameMode<ASFGameMode>();
	const TArray<TWeakObjectPtr<ASFDelver>> Delvers = Registry->Delvers;
	for (const TWeakObjectPtr<ASFDelver>& Delver : Delvers)
	{
		if (!Delver.IsValid() || FVector::Dist2D(Delver->GetActorLocation(), GetActorLocation()) > EscapeRadius)
		{
			continue;
		}
		// Downed friends can be carried by the light too, as long as they crawl in.
		Delver->GateDwell = GateState == ESFGateState::Open ? Delver->GateDwell + DeltaSeconds : 0.f;
		if (Delver->GateDwell >= EscapeSeconds && Mode)
		{
			Mode->Escape(*Delver);
		}
	}
}
