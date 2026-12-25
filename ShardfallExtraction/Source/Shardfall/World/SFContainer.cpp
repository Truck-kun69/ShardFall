#include "World/SFContainer.h"

#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "Player/SFDelver.h"
#include "Rules/SFRules.h"
#include "World/SFGameState.h"
#include "World/SFPickup.h"
#include "World/SFRegistry.h"
#include "World/SFShapes.h"
#include "World/SFTuning.h"

namespace
{
	struct FLook
	{
		const TCHAR* Name;
		FLinearColor Color;
	};

	FLook LookOf(ESFLootTable Table)
	{
		switch (Table)
		{
		case ESFLootTable::Industrial: return { TEXT("Tool Crate"), FLinearColor(0.55f, 0.32f, 0.08f) };
		case ESFLootTable::Arsenal: return { TEXT("Weapon Locker"), FLinearColor(0.16f, 0.28f, 0.14f) };
		case ESFLootTable::Medical: return { TEXT("Field Chest"), FLinearColor(0.75f, 0.72f, 0.68f) };
		case ESFLootTable::Crystal: return { TEXT("Shard Cyst"), FLinearColor(0.2f, 0.55f, 0.85f) };
		default: return { TEXT("Old Trunk"), FLinearColor(0.28f, 0.17f, 0.09f) };
		}
	}
}

ASFContainer::ASFContainer()
{
	bReplicates = true;
	SetNetUpdateFrequency(5.f);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASFContainer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASFContainer, Table);
	DOREPLIFETIME(ASFContainer, bSearched);
}

void ASFContainer::BeginPlay()
{
	Super::BeginPlay();
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Interactables.Add(this);
	}
	const FLinearColor Color = LookOf(Table).Color;
	SFShapes::Add(this, RootComponent, ESFShape::Cube, FVector(0.0, 0.0, 30.0), FVector(70.0, 110.0, 60.0), Color, ESFCollision::Solid, FRotator::ZeroRotator, TEXT("Box"))->SetNetAddressable();
	Lid = SFShapes::Add(this, RootComponent, ESFShape::Cube, FVector(0.0, 0.0, 66.0), FVector(76.0, 116.0, 12.0), Color * 1.6f);
	OnRep_Searched();
}

void ASFContainer::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Interactables.Remove(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ASFContainer::OnRep_Searched()
{
	if (Lid && bSearched)
	{
		Lid->SetRelativeLocationAndRotation(FVector(-48.0, 0.0, 84.0), FRotator(70.f, 0.f, 0.f));
	}
}

bool ASFContainer::CanInteract(const ASFDelver& Who) const
{
	return !bSearched && !Who.bDowned;
}

FString ASFContainer::Prompt(const ASFDelver& Who) const
{
	return FString(TEXT("Search ")) + LookOf(Table).Name;
}

void ASFContainer::Interact(ASFDelver& Who)
{
	bSearched = true;
	OnRep_Searched();
	Who.Searched += 1;

	const ASFGameState* State = ASFGameState::Get(this);
	float Luck = USFTuning::Get().LootLuckBonus + 0.08f * SFRules::WorkshopLevel(Who.Workshop, ESFWorkshop::ScavengersNose);
	Luck += State ? SFRules::ThreatLuck(State->Threat) + (State->Condition == ESFCondition::Nightfall ? 0.15f : 0.f) : 0.f;

	FRandomStream Random(FMath::Rand());
	const FVector Front = GetActorLocation() + GetActorForwardVector() * 110.0;
	for (const FSFItemStack& Item : SFRules::RollLoot(Table, Random, Luck))
	{
		ASFPickup::Drop(GetWorld(), Front, Item, 70.f);
	}
	ASFGameState::PlayCue(this, ESFCue::Search, GetActorLocation(), 0.f);
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Noise(GetActorLocation(), 700.f);
	}
}
