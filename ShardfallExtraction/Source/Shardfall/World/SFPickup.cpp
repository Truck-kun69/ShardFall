#include "World/SFPickup.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Player/SFDelver.h"
#include "Player/SFInventoryComponent.h"
#include "Rules/SFCatalog.h"
#include "World/SFGameState.h"
#include "World/SFRegistry.h"
#include "World/SFShapes.h"

ASFPickup::ASFPickup()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(RootComponent);
	Glow->SetRelativeLocation(FVector(0.0, 0.0, 40.0));
	Glow->SetCastShadows(false);
	Glow->SetAttenuationRadius(160.f);
	Glow->SetIntensity(700.f);
}

void ASFPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASFPickup, Stack);
}

void ASFPickup::BeginPlay()
{
	Super::BeginPlay();
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Interactables.Add(this);
	}

	const FSFItemDef* Def = SFCatalog::FindItem(Stack.Id);
	const ESFItemKind Kind = Def ? Def->Kind : ESFItemKind::Material;
	const ESFRarity Rarity = Kind == ESFItemKind::Weapon ? Stack.Rarity : Def ? Def->Rarity : ESFRarity::Common;
	const FLinearColor Color = SFCatalog::RarityColor(Rarity);

	ESFShape Primitive = ESFShape::Cube;
	FVector Size(26.0, 26.0, 26.0);
	switch (Kind)
	{
	case ESFItemKind::Weapon: Size = FVector(72.0, 9.0, 18.0); break;
	case ESFItemKind::Ammo: Size = FVector(30.0, 20.0, 14.0); break;
	case ESFItemKind::Gadget: Primitive = ESFShape::Sphere; break;
	case ESFItemKind::Heal: Primitive = ESFShape::Cylinder; Size = FVector(18.0, 18.0, 30.0); break;
	case ESFItemKind::Valuable: Primitive = ESFShape::Cone; Size = FVector(28.0, 28.0, 36.0); break;
	case ESFItemKind::Key: Primitive = ESFShape::Cone; Size = FVector(14.0, 14.0, 44.0); break;
	default: break;
	}
	Shape = SFShapes::Add(this, RootComponent, Primitive, FVector(0.0, 0.0, 32.0), Size, Color);
	Glow->SetLightColor(Color);
}

void ASFPickup::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Interactables.Remove(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ASFPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Shape)
	{
		Shape->AddLocalRotation(FRotator(0.f, 60.f * DeltaSeconds, 0.f));
	}
}

bool ASFPickup::CanInteract(const ASFDelver& Who) const
{
	return !Who.bDowned && Stack.IsValid();
}

FString ASFPickup::Prompt(const ASFDelver& Who) const
{
	return Who.Inventory->HasRoomFor(Stack) ? TEXT("Take ") + SFCatalog::DisplayName(Stack) : SFCatalog::DisplayName(Stack) + TEXT(" (no room)");
}

void ASFPickup::Interact(ASFDelver& Who)
{
	const int32 Left = Who.Inventory->Take(Stack);
	if (Left < Stack.Count)
	{
		ASFGameState::PlayCue(this, ESFCue::Pickup, GetActorLocation(), 0.f);
	}
	Stack.Count = Left;
	if (Left <= 0)
	{
		Destroy();
	}
}

ASFPickup* ASFPickup::Drop(UWorld* World, const FVector& Near, const FSFItemStack& Item, float Scatter)
{
	if (!World || !Item.IsValid())
	{
		return nullptr;
	}
	const float Angle = FMath::FRandRange(0.f, 2.f * UE_PI);
	const float Reach = Scatter * FMath::FRandRange(0.5f, 1.f);
	FVector Spot = Near + FVector(FMath::Cos(Angle) * Reach, FMath::Sin(Angle) * Reach, 0.f);

	// Stay on this side of any wall, then settle on whatever is below.
	const FCollisionObjectQueryParams Walls(ECC_WorldStatic);
	FHitResult Hit;
	const FVector Lift(0.0, 0.0, 60.0);
	if (World->LineTraceSingleByObjectType(Hit, Near + Lift, Spot + Lift, Walls))
	{
		Spot = Near;
	}
	if (World->LineTraceSingleByObjectType(Hit, Spot + Lift, Spot - FVector(0.0, 0.0, 3000.0), Walls))
	{
		Spot = Hit.ImpactPoint;
	}

	const FTransform Where(Spot);
	ASFPickup* Pickup = World->SpawnActorDeferred<ASFPickup>(ASFPickup::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Pickup)
	{
		Pickup->Stack = Item;
		Pickup->FinishSpawning(Where);
	}
	return Pickup;
}
