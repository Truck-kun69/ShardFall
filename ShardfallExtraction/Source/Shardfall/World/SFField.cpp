#include "World/SFField.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Rules/SFRules.h"
#include "World/SFGameState.h"
#include "World/SFPickup.h"
#include "World/SFRegistry.h"
#include "World/SFShapes.h"

ASFField::ASFField()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(RootComponent);
	Glow->SetRelativeLocation(FVector(0.0, 0.0, 90.0));
	Glow->SetCastShadows(false);
	Glow->SetIntensity(0.f);
}

void ASFField::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASFField, Kind);
	DOREPLIFETIME(ASFField, Radius);
	DOREPLIFETIME(ASFField, Seconds);
}

ASFField* ASFField::Place(UWorld* World, ESFFieldKind InKind, const FVector& Location, float Yaw, float InRadius, float InSeconds, float InDamage, AActor* Causer)
{
	const FTransform Where(FRotator(0.f, Yaw, 0.f), Location);
	ASFField* Field = World ? World->SpawnActorDeferred<ASFField>(ASFField::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn) : nullptr;
	if (Field)
	{
		Field->Kind = InKind;
		Field->Radius = InRadius;
		Field->Seconds = InSeconds;
		Field->Damage = InDamage;
		Field->Source = Causer;
		Field->FinishSpawning(Where);
	}
	return Field;
}

void ASFField::BeginPlay()
{
	Super::BeginPlay();
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Fields.Add(this);
	}

	FLinearColor Light(1.f, 0.4f, 0.1f);
	float Brightness = 12000.f;
	switch (Kind)
	{
	case ESFFieldKind::Fire:
		for (int32 Index = 0; Index < 9; ++Index)
		{
			const float Angle = FMath::DegreesToRadians(Index * 137.5f);
			const float Reach = Radius * 0.85f * FMath::Sqrt(Index / 9.f);
			Parts.Add(SFShapes::Add(this, RootComponent, ESFShape::Cone, FVector(FMath::Cos(Angle) * Reach, FMath::Sin(Angle) * Reach, 45.f),
				FVector(80.0, 80.0, 110.0), Index % 2 == 0 ? FLinearColor(1.f, 0.35f, 0.03f) : FLinearColor(1.f, 0.7f, 0.1f)));
		}
		break;
	case ESFFieldKind::Smoke:
		for (int32 Index = 0; Index < 7; ++Index)
		{
			const float Angle = FMath::DegreesToRadians(Index * 60.f);
			const float Reach = Index == 0 ? 0.f : Radius * 0.55f;
			Parts.Add(SFShapes::Add(this, RootComponent, ESFShape::Sphere, FVector(FMath::Cos(Angle) * Reach, FMath::Sin(Angle) * Reach, 130.f),
				FVector(Radius * 1.05f), FLinearColor(0.5f, 0.52f, 0.55f)));
		}
		Brightness = 0.f;
		break;
	case ESFFieldKind::Barrier:
		Parts.Add(SFShapes::Add(this, RootComponent, ESFShape::Cube, FVector(0.0, 0.0, 130.0), FVector(30.0, Radius * 2.f, 260.0),
			FLinearColor(0.95f, 0.75f, 0.25f), ESFCollision::Solid, FRotator::ZeroRotator, TEXT("Wall")));
		Parts[0]->SetNetAddressable();
		// Machines can't see or shoot through it. Delvers' bullets and cameras can.
		Parts[0]->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Parts[0]->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Light = FLinearColor(1.f, 0.8f, 0.3f);
		break;
	case ESFFieldKind::Decoy:
		Parts.Add(SFShapes::Add(this, RootComponent, ESFShape::Sphere, FVector(0.0, 0.0, 25.0), FVector(40.0), FLinearColor(0.8f, 0.4f, 1.f)));
		Light = FLinearColor(0.8f, 0.4f, 1.f);
		break;
	case ESFFieldKind::ShardImpact:
	case ESFFieldKind::Mortar:
	{
		// A disc on the ground shows where the strike lands; the falling cone shows when.
		Light = Kind == ESFFieldKind::ShardImpact ? FLinearColor(0.35f, 0.75f, 1.f) : FLinearColor(1.f, 0.15f, 0.08f);
		Parts.Add(SFShapes::Add(this, RootComponent, ESFShape::Cylinder, FVector(0.0, 0.0, 4.0), FVector(Radius * 2.f, Radius * 2.f, 6.0), Light));
		Parts.Add(SFShapes::Add(this, RootComponent, ESFShape::Cone, FVector(0.0, 0.0, 4000.0), FVector(90.0, 90.0, 260.0), Light, ESFCollision::None, FRotator(180.f, 0.f, 0.f)));
		break;
	}
	}
	Glow->SetLightColor(Light);
	Glow->SetAttenuationRadius(Radius * 2.5f);
	Glow->SetIntensity(Brightness);

	if (HasAuthority())
	{
		SetLifeSpan(Seconds + 0.1f);
	}
}

void ASFField::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Fields.Remove(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ASFField::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	if (Kind == ESFFieldKind::Fire)
	{
		for (int32 Index = 0; Index < Parts.Num(); ++Index)
		{
			Parts[Index]->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.1f + 0.45f * FMath::Sin(Age * 11.f + Index * 1.7f)));
		}
	}
	else if ((Kind == ESFFieldKind::ShardImpact || Kind == ESFFieldKind::Mortar) && Parts.Num() > 1)
	{
		const float Alpha = FMath::Clamp(Age / FMath::Max(0.1f, Seconds), 0.f, 1.f);
		Parts[1]->SetRelativeLocation(FVector(0.0, 0.0, FMath::Lerp(4000.f, 60.f, Alpha)));
	}

	if (!HasAuthority())
	{
		return;
	}
	if (Kind == ESFFieldKind::ShardImpact || Kind == ESFFieldKind::Mortar)
	{
		if (!bStruck && Age >= Seconds)
		{
			bStruck = true;
			Strike();
		}
		return;
	}
	NextPulse -= DeltaSeconds;
	if (NextPulse <= 0.f)
	{
		NextPulse = 0.5f;
		Pulse();
	}
}

void ASFField::Pulse()
{
	USFRegistry* Registry = USFRegistry::Get(this);
	if (!Registry)
	{
		return;
	}
	if (Kind == ESFFieldKind::Fire)
	{
		Registry->Blast(GetActorLocation(), Radius, Damage * 0.5f, Source.Get(), false, true);
	}
	else if (Kind == ESFFieldKind::Decoy)
	{
		Registry->Noise(GetActorLocation(), Radius);
		ASFGameState::PlayCue(this, ESFCue::Pickup, GetActorLocation(), 0.f);
	}
}

void ASFField::Strike()
{
	ASFGameState::PlayCue(this, ESFCue::Explosion, GetActorLocation() + FVector(0.0, 0.0, 50.0), Radius);
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		// Falling shards don't take sides. Mortars only hurt delvers.
		Registry->Blast(GetActorLocation(), Radius, Damage, Source.Get(), true, Kind == ESFFieldKind::ShardImpact);
	}
	if (Kind == ESFFieldKind::ShardImpact)
	{
		FRandomStream Random(FMath::Rand());
		for (const FSFItemStack& Item : SFRules::RollLoot(ESFLootTable::Crystal, Random, 0.3f))
		{
			ASFPickup::Drop(GetWorld(), GetActorLocation() + FVector(0.0, 0.0, 20.0), Item, 130.f);
		}
	}
}
