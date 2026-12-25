#pragma once

#include "Rules/SFCatalog.h"

/** The timer behind one gate. Kept free of actors so it can be tested. */
struct FSFGateLogic
{
	ESFGateKind Kind = ESFGateKind::Sanctuary;
	ESFGateState State = ESFGateState::Idle;
	float TimeLeft = 0.f;

	float ChargeSeconds() const { return Kind == ESFGateKind::Rift ? 8.f : 45.f; }
	float OpenSeconds() const { return Kind == ESFGateKind::Rift ? 15.f : 25.f; }
	float CooldownSeconds() const { return 40.f; }

	/** Starts charging. Returns false if the gate is busy. */
	bool Call();
	/** Moves time on. Returns true when the state changes. */
	bool Advance(float DeltaSeconds);
};

struct FSFDamageResult
{
	float ToShield = 0.f;
	float ToHealth = 0.f;
	bool bDepleted = false;
};

// The game's rules with no actors, no world and no UI. Tests: Tests/SFRulesTest.cpp
namespace SFRules
{
	constexpr int32 BasePackSlots = 12;
	constexpr float BasePackWeight = 30.f;
	constexpr int32 SafeSlots = 2;
	constexpr int32 StashSlots = 160;
	constexpr int32 ActiveContracts = 3;
	constexpr int32 MaxWorkshopLevel = 3;

	// --- Containers of items ---
	float TotalWeight(const TArray<FSFItemStack>& Items);
	int32 CountItem(const TArray<FSFItemStack>& Items, FName Id);
	/** Adds as much as fits and returns how many were left over. */
	int32 AddItem(TArray<FSFItemStack>& Items, const FSFItemStack& Item, int32 MaxSlots, float MaxWeight);
	/** Takes exactly Count, or takes nothing and returns false. */
	bool RemoveItem(TArray<FSFItemStack>& Items, FName Id, int32 Count);

	// --- Loot ---
	ESFRarity RollRarity(FRandomStream& Random, float Luck);
	TArray<FSFItemStack> RollLoot(ESFLootTable Table, FRandomStream& Random, float Luck);

	// --- Combat ---
	float RarityDamage(ESFRarity Rarity);
	float DistanceFalloff(float Distance, float Range);
	float WeaponDamage(const FSFWeaponDef& Weapon, const FSFItemStack& Stack, float Distance, bool bCrit);
	int32 MagazineSize(const FSFWeaponDef& Weapon, const FSFItemStack& Stack);
	float ReloadSeconds(const FSFWeaponDef& Weapon, const FSFItemStack& Stack);
	float NoiseRadius(const FSFWeaponDef& Weapon, const FSFItemStack& Stack);
	FSFDamageResult ApplyDamage(float& Shield, float& Health, float Amount);

	// --- Progress ---
	int32 XPForLevel(int32 Level);
	int32 LevelForXP(int32 XP);
	int32 WorkshopLevel(const TArray<int32>& Levels, ESFWorkshop Upgrade);
	int32 PackSlots(const TArray<int32>& Workshop);
	float PackWeight(const TArray<int32>& Workshop);
	float ThreatHealth(ESFThreat Threat);
	float ThreatDamage(ESFThreat Threat);
	float ThreatLuck(ESFThreat Threat);
	int32 ThreatMachineCount(ESFThreat Threat);

	// --- Trading, crafting, upgrades ---
	int32 SellValue(const FSFItemStack& Stack);
	int32 BuyPrice(const FSFItemStack& Stack);
	bool Buy(FSFProfile& Profile, const FSFItemStack& Stack);
	bool Sell(FSFProfile& Profile, int32 StashIndex);
	bool CanCraft(const FSFProfile& Profile, const FSFRecipe& Recipe);
	bool Craft(FSFProfile& Profile, const FSFRecipe& Recipe);
	bool CanUpgrade(const FSFProfile& Profile, const FSFWorkshopDef& Upgrade);
	bool Upgrade(FSFProfile& Profile, const FSFWorkshopDef& Upgrade);

	// --- Packing ---
	/** Moves a stash slot into the loadout: weapons to a hand, everything else to the pack. */
	bool Pack(FSFProfile& Profile, int32 StashIndex);
	bool Unpack(FSFProfile& Profile, int32 PackIndex);
	bool UnpackWeapon(FSFProfile& Profile, bool bPrimary);
	/** Fits a mod from the stash to a loadout weapon. The old mod goes back to the stash. */
	bool FitMod(FSFProfile& Profile, FName Mod, bool bPrimary);

	// --- A delve, start to finish ---
	FSFProfile NewProfile();
	/** Gives a pistol and ammo to anyone about to go out unarmed. */
	void AddStarterKit(FSFLoadout& Loadout);
	/** Takes the loadout out of the profile and remembers it as out on a delve. */
	FSFLoadout BeginDelve(FSFProfile& Profile);
	/** Puts gear back after a delve that never finished. Returns true if there was any. */
	bool RecoverDelve(FSFProfile& Profile);
	void FinishDelve(FSFProfile& Profile, const FSFRaidResult& Result);
	/** The server's check on whatever a client sent. */
	void SanitizeLoadout(FSFLoadout& Loadout);

	// --- Contracts ---
	void FillContracts(FSFProfile& Profile);
	void ScoreContracts(FSFProfile& Profile, const FSFRaidResult& Result);
	bool IsContractDone(const FSFContractProgress& Progress);
	bool ClaimContract(FSFProfile& Profile, int32 Index);
}
