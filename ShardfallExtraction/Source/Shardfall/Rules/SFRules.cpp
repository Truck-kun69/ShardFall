#include "Rules/SFRules.h"

bool FSFGateLogic::Call()
{
	if (State != ESFGateState::Idle)
	{
		return false;
	}
	State = ESFGateState::Charging;
	TimeLeft = ChargeSeconds();
	return true;
}

bool FSFGateLogic::Advance(float DeltaSeconds)
{
	if (State == ESFGateState::Idle)
	{
		return false;
	}
	TimeLeft -= DeltaSeconds;
	if (TimeLeft > 0.f)
	{
		return false;
	}
	switch (State)
	{
	case ESFGateState::Charging:
		State = ESFGateState::Open;
		TimeLeft = OpenSeconds();
		break;
	case ESFGateState::Open:
		State = ESFGateState::Cooldown;
		TimeLeft = CooldownSeconds();
		break;
	default:
		State = ESFGateState::Idle;
		TimeLeft = 0.f;
		break;
	}
	return true;
}

namespace SFRules
{
	namespace
	{
		constexpr float NoWeightLimit = 1.0e9f;

		// Used when gear is coming home: never throw anything away because the stash is full.
		void ReturnToStash(FSFProfile& Profile, const FSFItemStack& Stack)
		{
			if (Stack.IsValid())
			{
				AddItem(Profile.Stash, Stack, MAX_int32, NoWeightLimit);
			}
		}

		bool HasAll(const TArray<FSFItemStack>& Items, const TArray<FSFItemStack>& Needed)
		{
			for (const FSFItemStack& Need : Needed)
			{
				if (CountItem(Items, Need.Id) < Need.Count)
				{
					return false;
				}
			}
			return true;
		}

		bool IsKind(FName Id, ESFItemKind Kind)
		{
			const FSFItemDef* Def = SFCatalog::FindItem(Id);
			return Def && Def->Kind == Kind;
		}

		bool IsWeapon(const FSFItemStack& Stack)
		{
			return Stack.IsValid() && SFCatalog::FindWeapon(Stack.Id) != nullptr;
		}
	}

	float TotalWeight(const TArray<FSFItemStack>& Items)
	{
		float Sum = 0.f;
		for (const FSFItemStack& Stack : Items)
		{
			if (const FSFItemDef* Def = SFCatalog::FindItem(Stack.Id))
			{
				Sum += Def->Weight * Stack.Count;
			}
		}
		return Sum;
	}

	int32 CountItem(const TArray<FSFItemStack>& Items, FName Id)
	{
		int32 Sum = 0;
		for (const FSFItemStack& Stack : Items)
		{
			Sum += Stack.Id == Id ? Stack.Count : 0;
		}
		return Sum;
	}

	int32 AddItem(TArray<FSFItemStack>& Items, const FSFItemStack& Item, int32 MaxSlots, float MaxWeight)
	{
		const FSFItemDef* Def = SFCatalog::FindItem(Item.Id);
		if (!Def || Item.Count <= 0)
		{
			return FMath::Max(0, Item.Count);
		}

		int32 Remaining = Item.Count;
		int32 Allowed = Remaining;
		if (Def->Weight > 0.f)
		{
			// The small extra stops float rounding from refusing an item that exactly fits.
			const float Room = MaxWeight - TotalWeight(Items);
			const float Fits = FMath::Clamp((Room + 0.001f) / Def->Weight, 0.f, static_cast<float>(Remaining));
			Allowed = FMath::FloorToInt(Fits);
		}

		for (FSFItemStack& Stack : Items)
		{
			if (Allowed > 0 && Stack.StacksWith(Item) && Stack.Count < Def->MaxStack)
			{
				const int32 Moved = FMath::Min(Allowed, Def->MaxStack - Stack.Count);
				Stack.Count += Moved;
				Allowed -= Moved;
				Remaining -= Moved;
			}
		}
		while (Allowed > 0 && Items.Num() < MaxSlots)
		{
			FSFItemStack Fresh = Item;
			Fresh.Count = FMath::Min(Allowed, Def->MaxStack);
			Items.Add(Fresh);
			Allowed -= Fresh.Count;
			Remaining -= Fresh.Count;
		}
		return Remaining;
	}

	bool RemoveItem(TArray<FSFItemStack>& Items, FName Id, int32 Count)
	{
		if (Count <= 0 || CountItem(Items, Id) < Count)
		{
			return false;
		}
		for (int32 Index = Items.Num() - 1; Index >= 0 && Count > 0; --Index)
		{
			if (Items[Index].Id == Id)
			{
				const int32 Taken = FMath::Min(Count, Items[Index].Count);
				Items[Index].Count -= Taken;
				Count -= Taken;
				if (Items[Index].Count <= 0)
				{
					Items.RemoveAt(Index);
				}
			}
		}
		return true;
	}

	ESFRarity RollRarity(FRandomStream& Random, float Luck)
	{
		const float Roll = Random.FRand() * (1.f - FMath::Clamp(Luck, 0.f, 0.8f));
		if (Roll < 0.01f) { return ESFRarity::Relic; }
		if (Roll < 0.05f) { return ESFRarity::Epic; }
		if (Roll < 0.17f) { return ESFRarity::Rare; }
		if (Roll < 0.45f) { return ESFRarity::Uncommon; }
		return ESFRarity::Common;
	}

	TArray<FSFItemStack> RollLoot(ESFLootTable Table, FRandomStream& Random, float Luck)
	{
		const FSFLootTableDef& Def = SFCatalog::Loot(Table);
		const float SafeLuck = FMath::Clamp(Luck, 0.f, 0.8f);

		// Luck flattens the odds, so rare entries come up more often.
		TArray<float> Weights;
		float Sum = 0.f;
		for (const FSFLootEntry& Entry : Def.Entries)
		{
			const float Weight = FMath::Pow(Entry.Weight, 1.f - SafeLuck);
			Weights.Add(Weight);
			Sum += Weight;
		}

		TArray<FSFItemStack> Result;
		const int32 Rolls = Random.RandRange(Def.MinRolls, Def.MaxRolls);
		for (int32 Roll = 0; Roll < Rolls; ++Roll)
		{
			float Pick = Random.FRand() * Sum;
			int32 Chosen = Def.Entries.Num() - 1;
			for (int32 Index = 0; Index < Weights.Num(); ++Index)
			{
				Pick -= Weights[Index];
				if (Pick <= 0.f)
				{
					Chosen = Index;
					break;
				}
			}
			const FSFLootEntry& Entry = Def.Entries[Chosen];
			FSFItemStack Stack(Entry.Id, Random.RandRange(Entry.Min, Entry.Max));
			if (IsKind(Entry.Id, ESFItemKind::Weapon))
			{
				const ESFRarity Rolled = RollRarity(Random, SafeLuck);
				const ESFRarity Base = SFCatalog::FindItem(Entry.Id)->Rarity;
				Stack.Rarity = Rolled > Base ? Rolled : Base;
			}
			Result.Add(Stack);
		}
		return Result;
	}

	float RarityDamage(ESFRarity Rarity)
	{
		return 1.f + 0.08f * static_cast<float>(static_cast<int32>(Rarity));
	}

	float DistanceFalloff(float Distance, float Range)
	{
		const float Start = Range * 0.5f;
		if (Distance <= Start)
		{
			return 1.f;
		}
		const float Alpha = FMath::Clamp((Distance - Start) / FMath::Max(1.f, Range - Start), 0.f, 1.f);
		return 1.f - 0.5f * Alpha;
	}

	float WeaponDamage(const FSFWeaponDef& Weapon, const FSFItemStack& Stack, float Distance, bool bCrit)
	{
		float Damage = Weapon.Damage * RarityDamage(Stack.Rarity) * DistanceFalloff(Distance, Weapon.Range);
		if (Stack.Mod == FName(TEXT("mod_edge")))
		{
			Damage *= 1.15f;
		}
		return bCrit ? Damage * Weapon.CritMultiplier : Damage;
	}

	int32 MagazineSize(const FSFWeaponDef& Weapon, const FSFItemStack& Stack)
	{
		return Stack.Mod == FName(TEXT("mod_drum")) ? FMath::CeilToInt(Weapon.MagSize * 1.4f) : Weapon.MagSize;
	}

	float ReloadSeconds(const FSFWeaponDef& Weapon, const FSFItemStack& Stack)
	{
		return Stack.Mod == FName(TEXT("mod_quick")) ? Weapon.ReloadSeconds * 0.7f : Weapon.ReloadSeconds;
	}

	float NoiseRadius(const FSFWeaponDef& Weapon, const FSFItemStack& Stack)
	{
		return Stack.Mod == FName(TEXT("mod_hush")) ? Weapon.Noise * 0.4f : Weapon.Noise;
	}

	FSFDamageResult ApplyDamage(float& Shield, float& Health, float Amount)
	{
		FSFDamageResult Result;
		if (Amount <= 0.f || Health <= 0.f)
		{
			return Result;
		}
		Result.ToShield = FMath::Min(Shield, Amount);
		Shield -= Result.ToShield;
		Result.ToHealth = FMath::Min(Health, Amount - Result.ToShield);
		Health -= Result.ToHealth;
		Result.bDepleted = Health <= 0.f;
		return Result;
	}

	int32 XPForLevel(int32 Level)
	{
		// 0, 300, 700, 1200, 1800, ...
		const int32 Steps = FMath::Max(0, Level - 1);
		return 50 * Steps * (Steps + 5);
	}

	int32 LevelForXP(int32 XP)
	{
		int32 Level = 1;
		while (Level < 50 && XP >= XPForLevel(Level + 1))
		{
			++Level;
		}
		return Level;
	}

	int32 WorkshopLevel(const TArray<int32>& Levels, ESFWorkshop Upgrade)
	{
		const int32 Index = static_cast<int32>(Upgrade);
		return Levels.IsValidIndex(Index) ? FMath::Clamp(Levels[Index], 0, MaxWorkshopLevel) : 0;
	}

	int32 PackSlots(const TArray<int32>& Workshop)
	{
		return BasePackSlots + 3 * WorkshopLevel(Workshop, ESFWorkshop::PackFrame);
	}

	float PackWeight(const TArray<int32>& Workshop)
	{
		return BasePackWeight + 8.f * WorkshopLevel(Workshop, ESFWorkshop::PackFrame);
	}

	float ThreatHealth(ESFThreat Threat)
	{
		return Threat == ESFThreat::Scout ? 0.8f : Threat == ESFThreat::Standard ? 1.f : 1.35f;
	}

	float ThreatDamage(ESFThreat Threat)
	{
		return Threat == ESFThreat::Scout ? 0.65f : Threat == ESFThreat::Standard ? 1.f : 1.4f;
	}

	float ThreatLuck(ESFThreat Threat)
	{
		return Threat == ESFThreat::Scout ? 0.f : Threat == ESFThreat::Standard ? 0.12f : 0.35f;
	}

	int32 ThreatMachineCount(ESFThreat Threat)
	{
		return Threat == ESFThreat::Scout ? 18 : Threat == ESFThreat::Standard ? 26 : 36;
	}

	int32 SellValue(const FSFItemStack& Stack)
	{
		const FSFItemDef* Def = SFCatalog::FindItem(Stack.Id);
		if (!Def || Stack.Count <= 0)
		{
			return 0;
		}
		float Each = static_cast<float>(Def->Value);
		if (Def->Kind == ESFItemKind::Weapon)
		{
			Each *= 0.5f + 0.35f * static_cast<float>(static_cast<int32>(Stack.Rarity));
			if (const FSFItemDef* ModDef = SFCatalog::FindItem(Stack.Mod))
			{
				Each += ModDef->Value * 0.5f;
			}
		}
		else if (Def->Kind != ESFItemKind::Valuable && Def->Kind != ESFItemKind::Material)
		{
			Each *= 0.5f;
		}
		return FMath::Max(1, FMath::FloorToInt(Each * Stack.Count));
	}

	int32 BuyPrice(const FSFItemStack& Stack)
	{
		const FSFItemDef* Def = SFCatalog::FindItem(Stack.Id);
		return Def ? FMath::CeilToInt(Def->Value * Stack.Count * 1.6f) : 0;
	}

	bool Buy(FSFProfile& Profile, const FSFItemStack& Stack)
	{
		const int32 Price = BuyPrice(Stack);
		if (Price <= 0 || Profile.Credits < Price)
		{
			return false;
		}
		TArray<FSFItemStack> Trial = Profile.Stash;
		if (AddItem(Trial, Stack, StashSlots, NoWeightLimit) > 0)
		{
			return false;
		}
		Profile.Stash = Trial;
		Profile.Credits -= Price;
		return true;
	}

	bool Sell(FSFProfile& Profile, int32 StashIndex)
	{
		if (!Profile.Stash.IsValidIndex(StashIndex))
		{
			return false;
		}
		Profile.Credits += SellValue(Profile.Stash[StashIndex]);
		Profile.Stash.RemoveAt(StashIndex);
		return true;
	}

	bool CanCraft(const FSFProfile& Profile, const FSFRecipe& Recipe)
	{
		return LevelForXP(Profile.XP) >= Recipe.Level && HasAll(Profile.Stash, Recipe.Inputs);
	}

	bool Craft(FSFProfile& Profile, const FSFRecipe& Recipe)
	{
		if (!CanCraft(Profile, Recipe))
		{
			return false;
		}
		TArray<FSFItemStack> Trial = Profile.Stash;
		for (const FSFItemStack& Input : Recipe.Inputs)
		{
			RemoveItem(Trial, Input.Id, Input.Count);
		}
		if (AddItem(Trial, Recipe.Output, StashSlots, NoWeightLimit) > 0)
		{
			return false;
		}
		Profile.Stash = Trial;
		return true;
	}

	bool CanUpgrade(const FSFProfile& Profile, const FSFWorkshopDef& Def)
	{
		const int32 Level = WorkshopLevel(Profile.Workshop, Def.Upgrade);
		return Def.Credits.IsValidIndex(Level) && Def.Materials.IsValidIndex(Level)
			&& Profile.Credits >= Def.Credits[Level] && HasAll(Profile.Stash, Def.Materials[Level]);
	}

	bool Upgrade(FSFProfile& Profile, const FSFWorkshopDef& Def)
	{
		if (!CanUpgrade(Profile, Def))
		{
			return false;
		}
		const int32 Level = WorkshopLevel(Profile.Workshop, Def.Upgrade);
		Profile.Credits -= Def.Credits[Level];
		for (const FSFItemStack& Need : Def.Materials[Level])
		{
			RemoveItem(Profile.Stash, Need.Id, Need.Count);
		}
		Profile.Workshop.SetNumZeroed(static_cast<int32>(ESFWorkshop::Count));
		Profile.Workshop[static_cast<int32>(Def.Upgrade)] = Level + 1;
		return true;
	}

	bool Pack(FSFProfile& Profile, int32 StashIndex)
	{
		if (!Profile.Stash.IsValidIndex(StashIndex))
		{
			return false;
		}
		const FSFItemStack Item = Profile.Stash[StashIndex];
		if (IsWeapon(Item))
		{
			// Fill an empty hand first, then swap the primary.
			FSFItemStack& Hand = !Profile.Loadout.Primary.IsValid() ? Profile.Loadout.Primary
				: !Profile.Loadout.Secondary.IsValid() ? Profile.Loadout.Secondary : Profile.Loadout.Primary;
			const FSFItemStack Old = Hand;
			Hand = Item;
			Profile.Stash.RemoveAt(StashIndex);
			ReturnToStash(Profile, Old);
			return true;
		}
		const int32 Left = AddItem(Profile.Loadout.Pack, Item, PackSlots(Profile.Workshop), PackWeight(Profile.Workshop));
		if (Left == Item.Count)
		{
			return false;
		}
		if (Left > 0)
		{
			Profile.Stash[StashIndex].Count = Left;
		}
		else
		{
			Profile.Stash.RemoveAt(StashIndex);
		}
		return true;
	}

	bool Unpack(FSFProfile& Profile, int32 PackIndex)
	{
		if (!Profile.Loadout.Pack.IsValidIndex(PackIndex))
		{
			return false;
		}
		const FSFItemStack Item = Profile.Loadout.Pack[PackIndex];
		Profile.Loadout.Pack.RemoveAt(PackIndex);
		ReturnToStash(Profile, Item);
		return true;
	}

	bool UnpackWeapon(FSFProfile& Profile, bool bPrimary)
	{
		FSFItemStack& Hand = bPrimary ? Profile.Loadout.Primary : Profile.Loadout.Secondary;
		if (!Hand.IsValid())
		{
			return false;
		}
		ReturnToStash(Profile, Hand);
		Hand = FSFItemStack();
		return true;
	}

	bool FitMod(FSFProfile& Profile, FName Mod, bool bPrimary)
	{
		FSFItemStack& Hand = bPrimary ? Profile.Loadout.Primary : Profile.Loadout.Secondary;
		if (!Hand.IsValid() || !IsKind(Mod, ESFItemKind::Mod) || !RemoveItem(Profile.Stash, Mod, 1))
		{
			return false;
		}
		if (!Hand.Mod.IsNone())
		{
			ReturnToStash(Profile, FSFItemStack(Hand.Mod, 1));
		}
		Hand.Mod = Mod;
		return true;
	}

	FSFProfile NewProfile()
	{
		FSFProfile Profile;
		Profile.Credits = 400;
		Profile.Workshop.SetNumZeroed(static_cast<int32>(ESFWorkshop::Count));
		Profile.Loadout.Primary = FSFItemStack(TEXT("wpn_chatterbox"), 1);
		Profile.Loadout.Pack = {
			FSFItemStack(TEXT("ammo_light"), 120), FSFItemStack(TEXT("heal_bandage"), 3), FSFItemStack(TEXT("heal_shield"), 2),
			FSFItemStack(TEXT("gad_frag"), 2), FSFItemStack(TEXT("gad_decoy"), 1)
		};
		Profile.Stash = {
			FSFItemStack(TEXT("wpn_magpie"), 1), FSFItemStack(TEXT("ammo_light"), 120), FSFItemStack(TEXT("mat_scrap"), 10),
			FSFItemStack(TEXT("mat_cloth"), 8), FSFItemStack(TEXT("gad_smoke"), 2)
		};
		FillContracts(Profile);
		return Profile;
	}

	void AddStarterKit(FSFLoadout& Loadout)
	{
		if (IsWeapon(Loadout.Primary) || IsWeapon(Loadout.Secondary))
		{
			return;
		}
		Loadout.Primary = FSFItemStack(TEXT("wpn_magpie"), 1);
		const int32 Slots = PackSlots(Loadout.Workshop);
		const float Weight = PackWeight(Loadout.Workshop);
		AddItem(Loadout.Pack, FSFItemStack(TEXT("ammo_light"), 60), Slots, Weight);
		if (CountItem(Loadout.Pack, TEXT("heal_bandage")) == 0)
		{
			AddItem(Loadout.Pack, FSFItemStack(TEXT("heal_bandage"), 2), Slots, Weight);
		}
	}

	FSFLoadout BeginDelve(FSFProfile& Profile)
	{
		FSFLoadout Out = Profile.Loadout;
		Out.Workshop = Profile.Workshop;

		Profile.OutOnDelve = Out.Pack;
		Profile.OutOnDelve.Append(Out.Safe);
		if (Out.Primary.IsValid()) { Profile.OutOnDelve.Add(Out.Primary); }
		if (Out.Secondary.IsValid()) { Profile.OutOnDelve.Add(Out.Secondary); }

		Profile.Loadout.Primary = FSFItemStack();
		Profile.Loadout.Secondary = FSFItemStack();
		Profile.Loadout.Pack.Reset();
		Profile.Loadout.Safe.Reset();

		// Added after OutOnDelve is recorded, so a free kit can't be farmed by quitting.
		AddStarterKit(Out);
		return Out;
	}

	bool RecoverDelve(FSFProfile& Profile)
	{
		const bool bHadGear = Profile.OutOnDelve.Num() > 0;
		for (const FSFItemStack& Stack : Profile.OutOnDelve)
		{
			ReturnToStash(Profile, Stack);
		}
		Profile.OutOnDelve.Reset();
		return bHadGear;
	}

	void FinishDelve(FSFProfile& Profile, const FSFRaidResult& Result)
	{
		Profile.OutOnDelve.Reset();
		for (const FSFItemStack& Stack : Result.Items)
		{
			ReturnToStash(Profile, Stack);
		}
		Profile.XP += FMath::Max(0, Result.XP);
		Profile.Delves += 1;
		Profile.Escapes += Result.bEscaped ? 1 : 0;
		ScoreContracts(Profile, Result);
	}

	void SanitizeLoadout(FSFLoadout& Loadout)
	{
		if (static_cast<uint8>(Loadout.Operative) > static_cast<uint8>(ESFOperative::Stormwright))
		{
			Loadout.Operative = ESFOperative::Warden;
		}
		if (static_cast<uint8>(Loadout.Threat) > static_cast<uint8>(ESFThreat::Nightmare))
		{
			Loadout.Threat = ESFThreat::Standard;
		}
		for (int32& Level : Loadout.Workshop)
		{
			Level = FMath::Clamp(Level, 0, MaxWorkshopLevel);
		}

		for (FSFItemStack* Hand : { &Loadout.Primary, &Loadout.Secondary })
		{
			if (!IsWeapon(*Hand))
			{
				*Hand = FSFItemStack();
				continue;
			}
			Hand->Count = 1;
			Hand->Rarity = static_cast<ESFRarity>(FMath::Min<int32>(static_cast<int32>(Hand->Rarity), static_cast<int32>(ESFRarity::Relic)));
			if (!IsKind(Hand->Mod, ESFItemKind::Mod))
			{
				Hand->Mod = NAME_None;
			}
		}

		// Re-adding everything through AddItem drops unknown items and enforces slots, stacks and weight.
		TArray<FSFItemStack> Clean;
		for (const FSFItemStack& Stack : Loadout.Pack)
		{
			AddItem(Clean, Stack, PackSlots(Loadout.Workshop), PackWeight(Loadout.Workshop));
		}
		Loadout.Pack = Clean;

		TArray<FSFItemStack> CleanSafe;
		for (const FSFItemStack& Stack : Loadout.Safe)
		{
			AddItem(CleanSafe, Stack, SafeSlots, NoWeightLimit);
		}
		Loadout.Safe = CleanSafe;
		AddStarterKit(Loadout);
	}

	void FillContracts(FSFProfile& Profile)
	{
		const TArray<FSFContractDef>& All = SFCatalog::Contracts();
		while (Profile.Contracts.Num() < ActiveContracts && All.Num() >= ActiveContracts)
		{
			// Walk the list in order and start again at the end, skipping any still active.
			const FName Id = All[Profile.NextContract % All.Num()].Id;
			Profile.NextContract = (Profile.NextContract + 1) % All.Num();
			const bool bActive = Profile.Contracts.ContainsByPredicate([Id](const FSFContractProgress& Other) { return Other.Id == Id; });
			if (!bActive)
			{
				FSFContractProgress Fresh;
				Fresh.Id = Id;
				Profile.Contracts.Add(Fresh);
			}
		}
	}

	void ScoreContracts(FSFProfile& Profile, const FSFRaidResult& Result)
	{
		for (FSFContractProgress& Progress : Profile.Contracts)
		{
			const FSFContractDef* Def = SFCatalog::FindContract(Progress.Id);
			if (!Def)
			{
				continue;
			}
			int32 Gained = 0;
			switch (Def->Goal)
			{
			case ESFContractGoal::KillAny:
				for (const int32 Kills : Result.Kills)
				{
					Gained += Kills;
				}
				break;
			case ESFContractGoal::KillKind:
			{
				const int32 Index = static_cast<int32>(Def->Machine);
				Gained = Result.Kills.IsValidIndex(Index) ? Result.Kills[Index] : 0;
				break;
			}
			case ESFContractGoal::Escape:
				Gained = Result.bEscaped ? 1 : 0;
				break;
			case ESFContractGoal::BringItem:
				Gained = Result.bEscaped ? CountItem(Result.Items, Def->Item) : 0;
				break;
			case ESFContractGoal::Search:
				Gained = Result.Searched;
				break;
			}
			Progress.Done = FMath::Clamp(Progress.Done + Gained, 0, Def->Needed);
		}
	}

	bool IsContractDone(const FSFContractProgress& Progress)
	{
		const FSFContractDef* Def = SFCatalog::FindContract(Progress.Id);
		return Def && Progress.Done >= Def->Needed;
	}

	bool ClaimContract(FSFProfile& Profile, int32 Index)
	{
		if (!Profile.Contracts.IsValidIndex(Index) || !IsContractDone(Profile.Contracts[Index]))
		{
			return false;
		}
		const FSFContractDef* Def = SFCatalog::FindContract(Profile.Contracts[Index].Id);
		Profile.Credits += Def->Credits;
		Profile.XP += Def->XP;
		ReturnToStash(Profile, Def->Reward);
		Profile.Contracts.RemoveAt(Index);
		FillContracts(Profile);
		return true;
	}
}
