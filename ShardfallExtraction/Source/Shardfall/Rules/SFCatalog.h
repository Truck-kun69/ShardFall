#pragma once

#include "Rules/SFTypes.h"

// Every number a designer wants to change lives in SFCatalog.cpp.

struct FSFItemDef
{
	FName Id;
	FString Name;
	FString Blurb;
	ESFItemKind Kind = ESFItemKind::Material;
	ESFRarity Rarity = ESFRarity::Common;
	float Weight = 0.f;
	int32 MaxStack = 1;
	int32 Value = 0;
};

struct FSFWeaponDef
{
	FName Id;
	FName Ammo;
	float Damage = 0.f;
	float RoundsPerMinute = 0.f;
	int32 MagSize = 0;
	float ReloadSeconds = 0.f;
	float Range = 0.f;
	/** Half-angles in degrees. */
	float HipSpread = 0.f;
	float AimSpread = 0.f;
	float Recoil = 0.f;
	int32 Pellets = 1;
	bool bAutomatic = false;
	/** How far away machines hear it, in cm. */
	float Noise = 0.f;
	float CritMultiplier = 2.f;
	float AimFOV = 60.f;
	/** Zero means instant hit. */
	float ProjectileSpeed = 0.f;
	float BlastRadius = 0.f;
	/** Barrel length for the placeholder model, in cm. */
	float Length = 60.f;
};

struct FSFMachineDef
{
	ESFMachineKind Kind = ESFMachineKind::Lantern;
	FString Name;
	float Health = 100.f;
	float Speed = 300.f;
	float SightRange = 3000.f;
	float SightHalfAngle = 60.f;
	float AttackRange = 200.f;
	float Damage = 10.f;
	float Cooldown = 2.f;
	float Windup = 0.5f;
	int32 XP = 10;
	ESFLootTable Loot = ESFLootTable::SmallMachine;
	float Radius = 40.f;
	float HalfHeight = 60.f;
	bool bFlies = false;
	FLinearColor Color = FLinearColor::White;
};

struct FSFOperativeDef
{
	ESFOperative Operative = ESFOperative::Warden;
	FString Name;
	FString Ability;
	FString Blurb;
	FString Passive;
	float AbilityCooldown = 30.f;
	float BonusShield = 0.f;
	float DamageScale = 1.f;
	float ReloadScale = 1.f;
	float StaminaScale = 1.f;
	FLinearColor Color = FLinearColor::White;
};

struct FSFRecipe
{
	FSFItemStack Output;
	TArray<FSFItemStack> Inputs;
	/** Player level needed. */
	int32 Level = 1;
};

struct FSFWorkshopDef
{
	ESFWorkshop Upgrade = ESFWorkshop::PackFrame;
	FString Name;
	FString Blurb;
	/** Cost of each level, first level first. */
	TArray<int32> Credits;
	TArray<TArray<FSFItemStack>> Materials;
};

struct FSFContractDef
{
	FName Id;
	FString Name;
	FString Text;
	ESFContractGoal Goal = ESFContractGoal::KillAny;
	int32 Needed = 1;
	ESFMachineKind Machine = ESFMachineKind::Skitter;
	FName Item;
	int32 Credits = 0;
	int32 XP = 0;
	FSFItemStack Reward;
};

struct FSFLootEntry
{
	FName Id;
	float Weight = 1.f;
	int32 Min = 1;
	int32 Max = 1;
};

struct FSFLootTableDef
{
	int32 MinRolls = 1;
	int32 MaxRolls = 2;
	TArray<FSFLootEntry> Entries;
};

namespace SFCatalog
{
	const TArray<FSFItemDef>& Items();
	const TArray<FSFWeaponDef>& Weapons();
	const TArray<FSFMachineDef>& Machines();
	const TArray<FSFOperativeDef>& Operatives();
	const TArray<FSFRecipe>& Recipes();
	const TArray<FSFWorkshopDef>& Workshop();
	const TArray<FSFContractDef>& Contracts();
	const TArray<FSFItemStack>& TraderStock();
	const FSFLootTableDef& Loot(ESFLootTable Table);

	const FSFItemDef* FindItem(FName Id);
	const FSFWeaponDef* FindWeapon(FName Id);
	const FSFMachineDef& Machine(ESFMachineKind Kind);
	const FSFOperativeDef& Operative(ESFOperative Who);
	const FSFContractDef* FindContract(FName Id);

	FString DisplayName(const FSFItemStack& Stack);
	FString RarityName(ESFRarity Rarity);
	FString ConditionName(ESFCondition Condition);
	FString ConditionBlurb(ESFCondition Condition);
	FString ThreatName(ESFThreat Threat);
	FLinearColor RarityColor(ESFRarity Rarity);
}
