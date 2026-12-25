#pragma once

#include "CoreMinimal.h"
#include "SFTypes.generated.h"

UENUM(BlueprintType)
enum class ESFItemKind : uint8 { Weapon, Ammo, Gadget, Heal, Material, Valuable, Key, Mod };

UENUM(BlueprintType)
enum class ESFRarity : uint8 { Common, Uncommon, Rare, Epic, Relic };

UENUM(BlueprintType)
enum class ESFOperative : uint8 { Warden, Sparkcaller, Emberwitch, Stormwright };

UENUM(BlueprintType)
enum class ESFMachineKind : uint8 { Lantern, Skitter, Cinderling, Spindle, Mender, Colossus, Malakor };

UENUM(BlueprintType)
enum class ESFRaidPhase : uint8 { Hideout, Raid };

UENUM(BlueprintType)
enum class ESFCondition : uint8 { Clear, FogBank, Nightfall, Shardstorm, MalakorHunt };

UENUM(BlueprintType)
enum class ESFThreat : uint8 { Scout, Standard, Nightmare };

UENUM(BlueprintType)
enum class ESFGateKind : uint8 { Sanctuary, Rift };

UENUM(BlueprintType)
enum class ESFGateState : uint8 { Idle, Charging, Open, Cooldown };

UENUM(BlueprintType)
enum class ESFFieldKind : uint8 { Fire, Smoke, Barrier, Decoy, ShardImpact, Mortar };

UENUM(BlueprintType)
enum class ESFLootTable : uint8 { Household, Industrial, Arsenal, Medical, Crystal, SmallMachine, LargeMachine, Boss };

UENUM(BlueprintType)
enum class ESFWorkshop : uint8 { PackFrame, WardPlating, Hearth, GunBench, ScavengersNose, Count };

UENUM(BlueprintType)
enum class ESFContractGoal : uint8 { KillAny, KillKind, Escape, BringItem, Search };

/** One slot's worth of items. Weapons use Rarity and Mod; everything else ignores them. */
USTRUCT(BlueprintType)
struct FSFItemStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shardfall")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shardfall")
	int32 Count = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shardfall")
	ESFRarity Rarity = ESFRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shardfall")
	FName Mod;

	FSFItemStack() = default;
	FSFItemStack(FName InId, int32 InCount, ESFRarity InRarity = ESFRarity::Common, FName InMod = NAME_None)
		: Id(InId), Count(InCount), Rarity(InRarity), Mod(InMod) {}

	bool IsValid() const { return !Id.IsNone() && Count > 0; }
	bool StacksWith(const FSFItemStack& Other) const { return Id == Other.Id && Rarity == Other.Rarity && Mod == Other.Mod; }
};

/** What a player carries into a delve. */
USTRUCT()
struct FSFLoadout
{
	GENERATED_BODY()

	UPROPERTY() ESFOperative Operative = ESFOperative::Warden;
	UPROPERTY() ESFThreat Threat = ESFThreat::Standard;
	UPROPERTY() FSFItemStack Primary;
	UPROPERTY() FSFItemStack Secondary;
	UPROPERTY() TArray<FSFItemStack> Pack;
	UPROPERTY() TArray<FSFItemStack> Safe;
	UPROPERTY() TArray<int32> Workshop;
};

/** What happened, sent from the server to the player who left or died. */
USTRUCT()
struct FSFRaidResult
{
	GENERATED_BODY()

	UPROPERTY() bool bEscaped = false;
	UPROPERTY() TArray<FSFItemStack> Items;
	/** Kills by ESFMachineKind index. */
	UPROPERTY() TArray<int32> Kills;
	UPROPERTY() int32 Searched = 0;
	UPROPERTY() int32 XP = 0;
	UPROPERTY() float SecondsSurvived = 0.f;
};

USTRUCT()
struct FSFContractProgress
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	UPROPERTY() int32 Done = 0;
};

/** Everything one player keeps between delves. */
USTRUCT()
struct FSFProfile
{
	GENERATED_BODY()

	UPROPERTY() int32 Credits = 0;
	UPROPERTY() int32 XP = 0;
	UPROPERTY() int32 Delves = 0;
	UPROPERTY() int32 Escapes = 0;
	UPROPERTY() TArray<FSFItemStack> Stash;
	UPROPERTY() FSFLoadout Loadout;
	UPROPERTY() TArray<int32> Workshop;
	UPROPERTY() TArray<FSFContractProgress> Contracts;
	UPROPERTY() int32 NextContract = 0;
	UPROPERTY() float MouseSensitivity = 1.f;
	/** Gear currently out on a delve. Given back if the game closed before the delve ended. */
	UPROPERTY() TArray<FSFItemStack> OutOnDelve;
};
