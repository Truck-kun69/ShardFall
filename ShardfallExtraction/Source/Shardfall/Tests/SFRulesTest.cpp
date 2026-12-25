#include "Misc/AutomationTest.h"
#include "Rules/SFRules.h"
#include "Rules/SFValley.h"

#if WITH_DEV_AUTOMATION_TESTS

// In the editor: Tools > Test Automation, then tick "Shardfall".

#define SF_TEST(Class, Name) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "Shardfall." Name, EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter) \
	bool Class::RunTest(const FString& Parameters)

SF_TEST(FSFCatalogTest, "Catalog.EveryReferenceExists")
{
	for (const FSFWeaponDef& Weapon : SFCatalog::Weapons())
	{
		TestNotNull(TEXT("weapon has an item"), SFCatalog::FindItem(Weapon.Id));
		TestNotNull(TEXT("weapon has ammo"), SFCatalog::FindItem(Weapon.Ammo));
		TestTrue(TEXT("weapon fires"), Weapon.RoundsPerMinute > 0.f && Weapon.MagSize > 0 && Weapon.Pellets > 0);
	}
	for (int32 Index = 0; Index <= static_cast<int32>(ESFLootTable::Boss); ++Index)
	{
		for (const FSFLootEntry& Entry : SFCatalog::Loot(static_cast<ESFLootTable>(Index)).Entries)
		{
			const FSFItemDef* Def = SFCatalog::FindItem(Entry.Id);
			TestTrue(TEXT("loot exists and fits one stack"), Def && Entry.Min >= 1 && Entry.Max >= Entry.Min && Entry.Max <= Def->MaxStack);
		}
	}
	for (const FSFRecipe& Recipe : SFCatalog::Recipes())
	{
		TestNotNull(TEXT("recipe output"), SFCatalog::FindItem(Recipe.Output.Id));
		for (const FSFItemStack& Input : Recipe.Inputs)
		{
			TestNotNull(TEXT("recipe input"), SFCatalog::FindItem(Input.Id));
		}
	}
	for (const FSFWorkshopDef& Upgrade : SFCatalog::Workshop())
	{
		TestEqual(TEXT("upgrade prices"), Upgrade.Credits.Num(), SFRules::MaxWorkshopLevel);
		TestEqual(TEXT("upgrade materials"), Upgrade.Materials.Num(), SFRules::MaxWorkshopLevel);
	}
	for (const FSFContractDef& Contract : SFCatalog::Contracts())
	{
		TestNotNull(TEXT("contract reward"), SFCatalog::FindItem(Contract.Reward.Id));
	}
	for (int32 Index = 0; Index < SFCatalog::Machines().Num(); ++Index)
	{
		TestEqual(TEXT("machines are in enum order"), static_cast<int32>(SFCatalog::Machines()[Index].Kind), Index);
	}
	for (int32 Index = 0; Index < SFCatalog::Operatives().Num(); ++Index)
	{
		TestEqual(TEXT("delvers are in enum order"), static_cast<int32>(SFCatalog::Operatives()[Index].Operative), Index);
	}
	for (const FSFItemStack& Stock : SFCatalog::TraderStock())
	{
		TestTrue(TEXT("trader never pays more than they charge"), SFRules::BuyPrice(Stock) > SFRules::SellValue(Stock));
	}
	return true;
}

SF_TEST(FSFInventoryTest, "Rules.Inventory")
{
	TArray<FSFItemStack> Items;
	TestEqual(TEXT("all fits"), SFRules::AddItem(Items, FSFItemStack(TEXT("ammo_light"), 150), 12, 30.f), 0);
	TestEqual(TEXT("splits over the stack limit"), Items.Num(), 2);
	TestEqual(TEXT("tops up a part stack"), SFRules::AddItem(Items, FSFItemStack(TEXT("ammo_light"), 90), 2, 30.f), 0);
	TestEqual(TEXT("remainder is returned, not lost"), SFRules::AddItem(Items, FSFItemStack(TEXT("ammo_light"), 5), 2, 30.f), 5);

	TArray<FSFItemStack> Heavy;
	TestEqual(TEXT("weight limit"), SFRules::AddItem(Heavy, FSFItemStack(TEXT("mat_core"), 10), 12, 4.f), 5);
	TestEqual(TEXT("exact fit is allowed"), SFRules::CountItem(Heavy, TEXT("mat_core")), 5);

	TestFalse(TEXT("can't take more than there is"), SFRules::RemoveItem(Heavy, TEXT("mat_core"), 6));
	TestEqual(TEXT("failed take changes nothing"), SFRules::CountItem(Heavy, TEXT("mat_core")), 5);
	TestTrue(TEXT("take"), SFRules::RemoveItem(Heavy, TEXT("mat_core"), 5));
	TestEqual(TEXT("empty stacks go away"), Heavy.Num(), 0);
	TestEqual(TEXT("unknown items are refused"), SFRules::AddItem(Heavy, FSFItemStack(TEXT("nonsense"), 3), 12, 30.f), 3);
	return true;
}

SF_TEST(FSFCombatTest, "Rules.Combat")
{
	float Shield = 20.f;
	float Health = 100.f;
	FSFDamageResult Hit = SFRules::ApplyDamage(Shield, Health, 50.f);
	TestEqual(TEXT("shield first"), Hit.ToShield, 20.f);
	TestEqual(TEXT("rest to health"), Health, 70.f);
	Hit = SFRules::ApplyDamage(Shield, Health, 500.f);
	TestTrue(TEXT("depleted"), Hit.bDepleted);
	TestEqual(TEXT("health stops at zero"), Health, 0.f);
	TestFalse(TEXT("only depletes once"), SFRules::ApplyDamage(Shield, Health, 5.f).bDepleted);

	const FSFWeaponDef& Rifle = *SFCatalog::FindWeapon(TEXT("wpn_ridgeback"));
	const FSFItemStack Plain(TEXT("wpn_ridgeback"), 1);
	const FSFItemStack Edged(TEXT("wpn_ridgeback"), 1, ESFRarity::Relic, TEXT("mod_edge"));
	TestTrue(TEXT("crits hurt"), SFRules::WeaponDamage(Rifle, Plain, 0.f, true) > SFRules::WeaponDamage(Rifle, Plain, 0.f, false));
	TestTrue(TEXT("distance weakens"), SFRules::WeaponDamage(Rifle, Plain, Rifle.Range, false) < Rifle.Damage);
	TestTrue(TEXT("rarity and mods help"), SFRules::WeaponDamage(Rifle, Edged, 0.f, false) > Rifle.Damage * 1.4f);
	TestTrue(TEXT("quiet mod"), SFRules::NoiseRadius(Rifle, FSFItemStack(TEXT("wpn_ridgeback"), 1, ESFRarity::Common, TEXT("mod_hush"))) < Rifle.Noise * 0.5f);
	return true;
}

SF_TEST(FSFGateTest, "Rules.Gate")
{
	FSFGateLogic Gate;
	TestFalse(TEXT("idle gates don't tick"), Gate.Advance(100.f));
	TestTrue(TEXT("call"), Gate.Call());
	TestFalse(TEXT("can't call twice"), Gate.Call());
	TestFalse(TEXT("still charging"), Gate.Advance(44.f));
	TestTrue(TEXT("opens"), Gate.Advance(1.1f));
	TestTrue(TEXT("is open"), Gate.State == ESFGateState::Open);
	TestTrue(TEXT("closes"), Gate.Advance(26.f));
	TestTrue(TEXT("comes back"), Gate.Advance(41.f) && Gate.State == ESFGateState::Idle && Gate.Call());
	FSFGateLogic Rift;
	Rift.Kind = ESFGateKind::Rift;
	TestTrue(TEXT("the rift is quicker"), Rift.ChargeSeconds() < Gate.ChargeSeconds());
	return true;
}

SF_TEST(FSFDelveTest, "Rules.DelveNeverLosesOrCopiesGear")
{
	FSFProfile Profile = SFRules::NewProfile();
	Profile.Loadout.Safe.Add(FSFItemStack(TEXT("key_rift"), 1));
	const int32 AmmoBefore = SFRules::CountItem(Profile.Stash, TEXT("ammo_light")) + SFRules::CountItem(Profile.Loadout.Pack, TEXT("ammo_light"));

	// The game closes mid-delve.
	FSFLoadout Out = SFRules::BeginDelve(Profile);
	TestTrue(TEXT("took the gun"), Out.Primary.IsValid() && !Profile.Loadout.Primary.IsValid());
	TestTrue(TEXT("gear comes back"), SFRules::RecoverDelve(Profile));
	TestFalse(TEXT("but only once"), SFRules::RecoverDelve(Profile));
	TestEqual(TEXT("ammo is unchanged"), SFRules::CountItem(Profile.Stash, TEXT("ammo_light")), AmmoBefore);
	TestEqual(TEXT("weapon is back"), SFRules::CountItem(Profile.Stash, TEXT("wpn_chatterbox")), 1);
	TestEqual(TEXT("safe pocket is back"), SFRules::CountItem(Profile.Stash, TEXT("key_rift")), 1);

	// Leaving with nothing gives a kit, and quitting doesn't bank it.
	Out = SFRules::BeginDelve(Profile);
	TestTrue(TEXT("starter pistol"), Out.Primary.Id == FName(TEXT("wpn_magpie")));
	TestTrue(TEXT("starter ammo"), SFRules::CountItem(Out.Pack, TEXT("ammo_light")) > 0);
	TestFalse(TEXT("free kit isn't recoverable"), SFRules::RecoverDelve(Profile));

	// Finishing clears the insurance.
	SFRules::Pack(Profile, 0);
	SFRules::BeginDelve(Profile);
	FSFRaidResult Lost;
	SFRules::FinishDelve(Profile, Lost);
	TestFalse(TEXT("dead means gone"), SFRules::RecoverDelve(Profile));
	return true;
}

SF_TEST(FSFSanitizeTest, "Rules.SanitizeLoadout")
{
	FSFLoadout Bad;
	Bad.Operative = static_cast<ESFOperative>(77);
	Bad.Primary = FSFItemStack(TEXT("mat_scrap"), 5);
	Bad.Secondary = FSFItemStack(TEXT("wpn_sunder"), 900, static_cast<ESFRarity>(50), TEXT("mat_core"));
	Bad.Pack = { FSFItemStack(TEXT("nonsense"), 4), FSFItemStack(TEXT("ammo_cell"), 1000000), FSFItemStack(TEXT("gad_frag"), -3) };
	Bad.Safe = { FSFItemStack(TEXT("val_prism"), 50) };
	Bad.Workshop = { 99, -4 };
	SFRules::SanitizeLoadout(Bad);
	TestTrue(TEXT("delver"), Bad.Operative == ESFOperative::Warden);
	TestFalse(TEXT("scrap isn't a gun"), Bad.Primary.IsValid());
	TestTrue(TEXT("one legal launcher"), Bad.Secondary.Count == 1 && Bad.Secondary.Rarity == ESFRarity::Relic && Bad.Secondary.Mod.IsNone());
	TestTrue(TEXT("pack obeys the limits"), Bad.Pack.Num() <= SFRules::PackSlots(Bad.Workshop) && SFRules::TotalWeight(Bad.Pack) <= SFRules::PackWeight(Bad.Workshop) + 0.01f);
	TestEqual(TEXT("unknown items are gone"), SFRules::CountItem(Bad.Pack, TEXT("nonsense")), 0);
	TestTrue(TEXT("safe pocket limit"), Bad.Safe.Num() <= SFRules::SafeSlots);
	TestEqual(TEXT("workshop is clamped"), Bad.Workshop[0], 3);
	return true;
}

SF_TEST(FSFHideoutTest, "Rules.Hideout")
{
	FSFProfile Profile = SFRules::NewProfile();
	Profile.Credits = 5000;
	const FSFWorkshopDef& Frame = SFCatalog::Workshop()[0];
	const int32 SlotsBefore = SFRules::PackSlots(Profile.Workshop);
	TestTrue(TEXT("upgrade"), SFRules::Upgrade(Profile, Frame));
	TestTrue(TEXT("bigger pack"), SFRules::PackSlots(Profile.Workshop) > SlotsBefore);
	TestEqual(TEXT("credits spent"), Profile.Credits, 5000 - Frame.Credits[0]);
	TestFalse(TEXT("needs materials"), SFRules::Upgrade(Profile, Frame));

	const FSFRecipe& Ammo = SFCatalog::Recipes()[0];
	const int32 Scrap = SFRules::CountItem(Profile.Stash, TEXT("mat_scrap"));
	TestTrue(TEXT("craft"), SFRules::Craft(Profile, Ammo));
	TestEqual(TEXT("scrap used"), SFRules::CountItem(Profile.Stash, TEXT("mat_scrap")), Scrap - Ammo.Inputs[0].Count);

	Profile.Credits = 0;
	TestFalse(TEXT("no credit at the trader"), SFRules::Buy(Profile, FSFItemStack(TEXT("gad_frag"), 1)));
	TestTrue(TEXT("sell"), SFRules::Sell(Profile, 0) && Profile.Credits > 0);

	Profile.Stash.Add(FSFItemStack(TEXT("mod_grip"), 1));
	Profile.Stash.Add(FSFItemStack(TEXT("mod_edge"), 1));
	TestTrue(TEXT("fit"), SFRules::FitMod(Profile, TEXT("mod_grip"), true));
	TestTrue(TEXT("swap"), SFRules::FitMod(Profile, TEXT("mod_edge"), true));
	TestEqual(TEXT("old mod is returned"), SFRules::CountItem(Profile.Stash, TEXT("mod_grip")), 1);
	TestEqual(TEXT("level one"), SFRules::LevelForXP(0), 1);
	TestEqual(TEXT("level three"), SFRules::LevelForXP(SFRules::XPForLevel(3)), 3);
	return true;
}

SF_TEST(FSFContractTest, "Rules.Contracts")
{
	FSFProfile Profile = SFRules::NewProfile();
	TestEqual(TEXT("three at a time"), Profile.Contracts.Num(), SFRules::ActiveContracts);
	TestFalse(TEXT("not yet"), SFRules::ClaimContract(Profile, 0));
	FSFRaidResult Result;
	Result.bEscaped = true;
	Result.Searched = 40;
	Result.Kills.SetNumZeroed(SFCatalog::Machines().Num());
	Result.Kills[static_cast<int32>(ESFMachineKind::Skitter)] = 2;
	SFRules::FinishDelve(Profile, Result);
	TestTrue(TEXT("escape contract is done"), SFRules::IsContractDone(Profile.Contracts[0]));
	TestTrue(TEXT("search contract is done"), SFRules::IsContractDone(Profile.Contracts[1]));
	TestEqual(TEXT("progress is kept"), Profile.Contracts[2].Done, 2);
	const int32 Before = Profile.Credits;
	TestTrue(TEXT("claim"), SFRules::ClaimContract(Profile, 0));
	TestTrue(TEXT("paid"), Profile.Credits > Before);
	TestEqual(TEXT("replaced"), Profile.Contracts.Num(), SFRules::ActiveContracts);
	return true;
}

SF_TEST(FSFLootTest, "Rules.Loot")
{
	FRandomStream Random(7);
	int32 Plain = 0;
	int32 Lucky = 0;
	for (int32 Index = 0; Index < 4000; ++Index)
	{
		Plain += SFRules::RollRarity(Random, 0.f) >= ESFRarity::Rare ? 1 : 0;
		Lucky += SFRules::RollRarity(Random, 0.5f) >= ESFRarity::Rare ? 1 : 0;
	}
	TestTrue(TEXT("luck helps"), Lucky > Plain * 3 / 2);
	for (int32 Index = 0; Index < 500; ++Index)
	{
		const TArray<FSFItemStack> Loot = SFRules::RollLoot(static_cast<ESFLootTable>(Index % 8), Random, 0.3f);
		TestTrue(TEXT("never empty"), Loot.Num() > 0);
		for (const FSFItemStack& Stack : Loot)
		{
			TestTrue(TEXT("always real"), Stack.IsValid() && SFCatalog::FindItem(Stack.Id) != nullptr);
		}
	}
	return true;
}

namespace
{
	/** True if a point at standing height, with some elbow room, is inside a solid block. */
	bool IsInsideSolid(const FSFValleyPlan& Plan, const FVector& Point, float Room)
	{
		for (const FSFBlock& Block : Plan.Blocks)
		{
			const FVector Local = Block.Rotation.UnrotateVector(Point + FVector(0.0, 0.0, 90.0) - Block.Location);
			if (Block.bSolid && FMath::Abs(Local.X) < Block.Size.X * 0.5 + Room && FMath::Abs(Local.Y) < Block.Size.Y * 0.5 + Room
				&& FMath::Abs(Local.Z) < Block.Size.Z * 0.5 + 40.0)
			{
				return true;
			}
		}
		return false;
	}
}

SF_TEST(FSFValleyTest, "Valley.EverySeedIsPlayable")
{
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		const FSFValleyPlan Plan = SFValley::Plan(Seed, ESFThreat::Nightmare, ESFCondition::MalakorHunt, 1.f);
		TestEqual(TEXT("three gates"), Plan.Gates.Num(), 3);
		TestEqual(TEXT("four starts"), Plan.Starts.Num(), 4);
		TestTrue(TEXT("plenty to search"), Plan.Containers.Num() >= 25);
		TestTrue(TEXT("enough machines"), Plan.Machines.Num() >= SFRules::ThreatMachineCount(ESFThreat::Nightmare));
		TestTrue(TEXT("not too heavy to draw"), Plan.Blocks.Num() < 1100);
		for (const FVector& Start : Plan.Starts)
		{
			TestFalse(TEXT("start is clear"), IsInsideSolid(Plan, Start, 60.f));
			for (const FSFMachineSpot& Spot : Plan.Machines)
			{
				TestTrue(TEXT("a quiet start"), FVector::Dist2D(Start, Spot.Location) > 3000.f);
			}
		}
		for (const FSFGateSpot& Gate : Plan.Gates)
		{
			TestFalse(TEXT("gate is clear"), IsInsideSolid(Plan, Gate.Location, 400.f));
			TestTrue(TEXT("gate is in the valley"), FMath::Abs(Gate.Location.X) < SFValley::HalfSize && FMath::Abs(Gate.Location.Y) < SFValley::HalfSize);
		}
		for (const FSFContainerSpot& Spot : Plan.Containers)
		{
			TestFalse(TEXT("container can be reached"), IsInsideSolid(Plan, Spot.Location, 0.f));
		}
	}
	const FSFValleyPlan A = SFValley::Plan(42, ESFThreat::Standard, ESFCondition::Clear, 1.f);
	const FSFValleyPlan B = SFValley::Plan(42, ESFThreat::Standard, ESFCondition::Clear, 1.f);
	TestTrue(TEXT("same seed, same valley"), A.Blocks.Num() == B.Blocks.Num() && A.Blocks.Last().Location == B.Blocks.Last().Location);
	return true;
}

#undef SF_TEST

#endif
