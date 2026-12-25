#include "World/SFGameMode.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "Machines/SFMachine.h"
#include "Player/SFDelver.h"
#include "Player/SFInventoryComponent.h"
#include "Player/SFPlayerController.h"
#include "Rules/SFRules.h"
#include "Shardfall.h"
#include "UI/SFHUD.h"
#include "World/SFContainer.h"
#include "World/SFField.h"
#include "World/SFGameState.h"
#include "World/SFGate.h"
#include "World/SFPickup.h"
#include "World/SFProjectile.h"
#include "World/SFRegistry.h"
#include "World/SFTuning.h"
#include "World/SFValleyActor.h"

ASFGameMode::ASFGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr;
	PlayerControllerClass = ASFPlayerController::StaticClass();
	GameStateClass = ASFGameState::StaticClass();
	HUDClass = ASFHUD::StaticClass();
}

void ASFGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
}

template <typename T>
T* ASFGameMode::Place(const FVector& Location, float Yaw, TFunctionRef<void(T&)> Prepare)
{
	const FTransform Where(FRotator(0.f, Yaw, 0.f), Location);
	T* Actor = GetWorld()->SpawnActorDeferred<T>(T::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Actor)
	{
		Prepare(*Actor);
		Actor->FinishSpawning(Where);
		RaidActors.Add(Actor);
	}
	return Actor;
}

void ASFGameMode::StartRaid(ESFThreat Threat)
{
	ASFGameState* State = GetGameState<ASFGameState>();
	const USFTuning& Tuning = USFTuning::Get();

	FSFValleySetup Setup;
	Setup.Seed = FMath::Rand();
	Setup.Threat = Threat;
	Setup.MachineCountScale = Tuning.MachineCountScale;
	const float Roll = FMath::FRand();
	Setup.Condition = Roll < 0.35f ? ESFCondition::Clear : Roll < 0.52f ? ESFCondition::FogBank : Roll < 0.69f ? ESFCondition::Nightfall
		: Roll < 0.86f ? ESFCondition::Shardstorm : ESFCondition::MalakorHunt;
	UE_LOG(LogShardfall, Log, TEXT("Delve starts: seed %d, condition %d"), Setup.Seed, static_cast<int32>(Setup.Condition));

	State->Threat = Threat;
	State->Condition = Setup.Condition;
	State->Phase = ESFRaidPhase::Raid;
	State->RaidEndsAt = GetWorld()->GetTimeSeconds() + Tuning.RaidMinutes * 60.f;
	State->Valley = Place<ASFValleyActor>(FVector::ZeroVector, 0.f, [&](ASFValleyActor&) {});
	State->Valley->Setup(Setup);

	const FSFValleyPlan& Plan = State->Valley->GetPlan();
	for (const FSFContainerSpot& Spot : Plan.Containers)
	{
		Place<ASFContainer>(Spot.Location, Spot.Yaw, [&](ASFContainer& Box) { Box.Table = Spot.Table; });
	}
	for (const FSFGateSpot& Spot : Plan.Gates)
	{
		Place<ASFGate>(Spot.Location, 0.f, [&](ASFGate& Gate) { Gate.Kind = Spot.Kind; });
	}
	for (const FSFMachineSpot& Spot : Plan.Machines)
	{
		ASFMachine::Spawn(GetWorld(), Spot.Kind, Spot.Location);
	}

	Spent.Reset();
	NextStart = 0;
	RaidStartedAt = GetWorld()->GetTimeSeconds();
	NextStrike = 12.f;
	NextPatrol = 100.f;
	LastSecondsLeft = Tuning.RaidMinutes * 60.f;
	ASFGameState::Announce(this, SFCatalog::ConditionName(Setup.Condition) + TEXT(": ") + SFCatalog::ConditionBlurb(Setup.Condition));
}

FString ASFGameMode::Deploy(ASFPlayerController& Player, FSFLoadout Loadout)
{
	ASFGameState* State = GetGameState<ASFGameState>();
	if (Player.GetPawn())
	{
		return TEXT("You're already out there.");
	}
	SFRules::SanitizeLoadout(Loadout);
	if (State->Phase == ESFRaidPhase::Hideout)
	{
		StartRaid(Loadout.Threat);
	}
	else if (Spent.Contains(&Player))
	{
		return TEXT("Your friends are still in the valley. You can go again when they're out.");
	}
	else if (State->SecondsLeft() < 180.f)
	{
		return TEXT("Too late to join this delve. Wait for the next one.");
	}

	const TArray<FVector>& Starts = State->Valley->GetPlan().Starts;
	const FVector Spot = Starts[NextStart++ % Starts.Num()] + FVector(0.0, 0.0, 110.0);
	// Face the middle of the valley.
	const float Yaw = static_cast<float>((FVector::ZeroVector - Spot).Rotation().Yaw);
	const FTransform Where(FRotator(0.f, Yaw, 0.f), Spot);
	ASFDelver* Delver = GetWorld()->SpawnActorDeferred<ASFDelver>(ASFDelver::StaticClass(), Where, &Player, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Delver)
	{
		return TEXT("Something is blocking the way in. Try again.");
	}
	Delver->SetLoadout(Loadout);
	Delver->FinishSpawning(Where);
	Player.Possess(Delver);
	Player.ClientSetRotation(FRotator(-8.f, Yaw, 0.f));
	Spent.Add(&Player);
	return FString();
}

void ASFGameMode::SendHome(ASFDelver& Delver, bool bEscaped)
{
	FSFRaidResult Result;
	Result.bEscaped = bEscaped;
	Result.Items = bEscaped ? Delver.Inventory->Everything() : Delver.Inventory->Safe;
	Result.Kills = Delver.Kills;
	Result.Searched = Delver.Searched;
	Result.SecondsSurvived = static_cast<float>(GetWorld()->GetTimeSeconds() - Delver.DeployedAt);
	// Half the experience survives you, because learning the hard way is still learning.
	const int32 Earned = Delver.XPEarned + 8 * Delver.Searched + (bEscaped ? 150 : 0);
	Result.XP = bEscaped ? Earned : Earned / 2;

	ASFPlayerController* Player = Cast<ASFPlayerController>(Delver.GetController());
	Delver.bGone = true;
	if (Player)
	{
		Player->UnPossess();
		Player->ClientRaidResult(Result);
	}
	Delver.Destroy();
}

void ASFGameMode::Escape(ASFDelver& Delver)
{
	if (!Delver.bGone)
	{
		ASFGameState::Announce(this, Delver.DelverName() + TEXT(" made it out"));
		SendHome(Delver, true);
	}
}

void ASFGameMode::Lose(ASFDelver& Delver, const FString& Reason)
{
	if (Delver.bGone)
	{
		return;
	}
	ASFGameState::Announce(this, Delver.DelverName() + TEXT(" ") + Reason);
	// Leave the pack behind, so a friend can carry it home.
	for (const FSFItemStack& Item : Delver.Inventory->Unprotected())
	{
		ASFPickup::Drop(GetWorld(), Delver.GetActorLocation(), Item, 150.f);
	}
	SendHome(Delver, false);
}

void ASFGameMode::EndRaid()
{
	ASFGameState* State = GetGameState<ASFGameState>();
	State->Phase = ESFRaidPhase::Hideout;
	State->Valley = nullptr;
	for (AActor* Actor : RaidActors)
	{
		if (IsValid(Actor))
		{
			Actor->Destroy();
		}
	}
	RaidActors.Reset();

	// Machines, drops and effects come and go during a delve, so sweep them by type.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		if (Actor->IsA<ASFMachine>() || Actor->IsA<ASFPickup>() || Actor->IsA<ASFField>() || Actor->IsA<ASFProjectile>())
		{
			Actor->Destroy();
		}
	}
}

void ASFGameMode::Warn(float SecondsLeft, float Mark, const FString& Text)
{
	if (LastSecondsLeft > Mark && SecondsLeft <= Mark)
	{
		ASFGameState::Announce(this, Text);
	}
}

void ASFGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ASFGameState* State = GetGameState<ASFGameState>();
	USFRegistry* Registry = USFRegistry::Get(this);
	if (!State || !Registry || State->Phase != ESFRaidPhase::Raid)
	{
		return;
	}

	const float SecondsLeft = State->SecondsLeft();
	Warn(SecondsLeft, 300.f, TEXT("Five minutes until the valley collapses"));
	Warn(SecondsLeft, 120.f, TEXT("Two minutes. Get to a gate"));
	Warn(SecondsLeft, 30.f, TEXT("Thirty seconds"));
	LastSecondsLeft = SecondsLeft;

	if (SecondsLeft <= 0.f)
	{
		const TArray<TWeakObjectPtr<ASFDelver>> Delvers = Registry->Delvers;
		for (const TWeakObjectPtr<ASFDelver>& Delver : Delvers)
		{
			if (Delver.IsValid())
			{
				Lose(*Delver, TEXT("was lost with the valley"));
			}
		}
	}

	// Covers everything: escaped, died, abandoned or disconnected.
	if (Registry->Delvers.Num() == 0 && GetWorld()->GetTimeSeconds() - RaidStartedAt > 1.0)
	{
		EndRaid();
		return;
	}
	TickEvents(DeltaSeconds);
}

void ASFGameMode::TickEvents(float DeltaSeconds)
{
	const ASFGameState* State = GetGameState<ASFGameState>();
	const TArray<TWeakObjectPtr<ASFDelver>>& Delvers = USFRegistry::Get(this)->Delvers;
	if (Delvers.Num() == 0)
	{
		return;
	}
	const ASFDelver* Anyone = Delvers[FMath::RandRange(0, Delvers.Num() - 1)].Get();
	if (!Anyone)
	{
		return;
	}

	if (State->Condition == ESFCondition::Shardstorm)
	{
		NextStrike -= DeltaSeconds;
		if (NextStrike <= 0.f)
		{
			NextStrike = FMath::FRandRange(4.f, 9.f);
			const FVector Offset = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).RotateVector(FVector(FMath::FRandRange(200.f, 2600.f), 0.f, 0.f));
			FVector Spot = Anyone->GetActorLocation() + Offset;
			Spot.X = FMath::Clamp(Spot.X, -11000.0, 11000.0);
			Spot.Y = FMath::Clamp(Spot.Y, -11000.0, 11000.0);
			Spot.Z = 0.0;
			ASFField::Place(GetWorld(), ESFFieldKind::ShardImpact, Spot, 0.f, 380.f, 2.6f, 65.f, nullptr);
		}
	}

	// The longer you stay, the more of them come looking.
	NextPatrol -= DeltaSeconds;
	if (NextPatrol <= 0.f)
	{
		NextPatrol = State->Threat == ESFThreat::Nightmare ? 60.f : 95.f;
		SpawnWave(Anyone->GetActorLocation(), 2, 4500.f);
	}
}

void ASFGameMode::SpawnWave(const FVector& Target, int32 Count, float Distance)
{
	const TArray<TWeakObjectPtr<ASFMachine>>& Alive = USFRegistry::Get(this)->Machines;
	for (int32 Index = 0; Index < Count && Alive.Num() < 70; ++Index)
	{
		const FVector Offset = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).RotateVector(FVector(Distance, 0.f, 0.f));
		FVector Spot = Target + Offset;
		Spot.X = FMath::Clamp(Spot.X, -11000.0, 11000.0);
		Spot.Y = FMath::Clamp(Spot.Y, -11000.0, 11000.0);
		Spot.Z = 0.0;
		// Don't drop one inside a building.
		if (GetWorld()->OverlapAnyTestByObjectType(Spot + FVector(0.0, 0.0, 160.0), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(120.f)))
		{
			continue;
		}
		const float Pick = FMath::FRand();
		const ESFMachineKind Kind = Pick < 0.55f ? ESFMachineKind::Skitter : Pick < 0.8f ? ESFMachineKind::Cinderling : Pick < 0.92f ? ESFMachineKind::Spindle : ESFMachineKind::Mender;
		if (ASFMachine* Machine = ASFMachine::Spawn(GetWorld(), Kind, Spot))
		{
			Machine->HearNoise(Target);
		}
	}
}

void ASFGameMode::OnGateCalled(ASFGate& Gate)
{
	const ASFGameState* State = GetGameState<ASFGameState>();
	if (Gate.Kind == ESFGateKind::Rift)
	{
		ASFGameState::Announce(this, TEXT("The Crimson Rift is opening"));
		return;
	}
	ASFGameState::Announce(this, TEXT("Sanctuary Gate called. Machines heard it. Hold out 45 seconds"));
	const int32 Count = State->Threat == ESFThreat::Scout ? 3 : State->Threat == ESFThreat::Standard ? 5 : 8;
	SpawnWave(Gate.GetActorLocation(), Count, 3800.f);
}

void ASFGameMode::OnMachineDown(ASFMachine& Machine)
{
	const FSFMachineDef& Def = SFCatalog::Machine(Machine.Kind);
	const ASFGameState* State = GetGameState<ASFGameState>();

	// Friends share the credit.
	for (const TWeakObjectPtr<ASFDelver>& Delver : USFRegistry::Get(this)->Delvers)
	{
		if (Delver.IsValid())
		{
			Delver->Kills[static_cast<int32>(Machine.Kind)] += 1;
			Delver->XPEarned += Def.XP;
		}
	}

	FRandomStream Random(FMath::Rand());
	const float Luck = SFRules::ThreatLuck(State->Threat) + USFTuning::Get().LootLuckBonus;
	const FVector Spot = Machine.GetActorLocation();
	for (const FSFItemStack& Item : SFRules::RollLoot(Def.Loot, Random, Luck))
	{
		ASFPickup::Drop(GetWorld(), Spot, Item, 60.f + Def.Radius);
	}
	if (Machine.Kind == ESFMachineKind::Colossus)
	{
		ASFPickup::Drop(GetWorld(), Spot, FSFItemStack(TEXT("mat_heart"), 1), 200.f);
		ASFGameState::Announce(this, TEXT("The Colossus has fallen"));
	}
	else if (Machine.Kind == ESFMachineKind::Malakor)
	{
		ASFPickup::Drop(GetWorld(), Spot, FSFItemStack(TEXT("mat_crown"), 2), 200.f);
		ASFPickup::Drop(GetWorld(), Spot, FSFItemStack(TEXT("key_rift"), 1), 200.f);
		ASFGameState::Announce(this, TEXT("Malakor is broken. For now"));
	}
}
