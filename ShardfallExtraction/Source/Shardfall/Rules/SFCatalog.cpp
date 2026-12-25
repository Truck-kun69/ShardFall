#include "Rules/SFCatalog.h"

namespace SFCatalog
{
	const TArray<FSFItemDef>& Items()
	{
		using K = ESFItemKind;
		using R = ESFRarity;
		//	Id, name, description, kind, rarity, weight (kg), stack size, value (credits)
		static const TArray<FSFItemDef> Table = {
			{ TEXT("wpn_magpie"), TEXT("Magpie"), TEXT("Pistol. Cheap, quick, always there for you."), K::Weapon, R::Common, 1.2f, 1, 120 },
			{ TEXT("wpn_chatterbox"), TEXT("Chatterbox"), TEXT("Submachine gun. Never stops talking."), K::Weapon, R::Common, 2.6f, 1, 380 },
			{ TEXT("wpn_ridgeback"), TEXT("Ridgeback"), TEXT("Rifle. Does everything well enough."), K::Weapon, R::Uncommon, 3.6f, 1, 620 },
			{ TEXT("wpn_barndoor"), TEXT("Barndoor"), TEXT("Shotgun. You won't miss from here."), K::Weapon, R::Uncommon, 3.8f, 1, 560 },
			{ TEXT("wpn_longwinter"), TEXT("Longwinter"), TEXT("Marksman rifle. One shot, heard for miles."), K::Weapon, R::Rare, 5.2f, 1, 1150 },
			{ TEXT("wpn_threshold"), TEXT("Threshold"), TEXT("Machine gun. Heavy, slow, persuasive."), K::Weapon, R::Rare, 7.5f, 1, 1300 },
			{ TEXT("wpn_prism"), TEXT("Prism"), TEXT("Crystal rifle. Ruinous against weak points."), K::Weapon, R::Epic, 3.4f, 1, 2100 },
			{ TEXT("wpn_sunder"), TEXT("Sunder"), TEXT("Launcher. Mind the walls."), K::Weapon, R::Epic, 6.0f, 1, 2400 },

			{ TEXT("ammo_light"), TEXT("Light Rounds"), TEXT("For the Magpie and Chatterbox."), K::Ammo, R::Common, 0.01f, 120, 1 },
			{ TEXT("ammo_heavy"), TEXT("Heavy Rounds"), TEXT("For the Ridgeback, Longwinter and Threshold."), K::Ammo, R::Common, 0.02f, 90, 2 },
			{ TEXT("ammo_shell"), TEXT("Shells"), TEXT("For the Barndoor."), K::Ammo, R::Common, 0.04f, 40, 4 },
			{ TEXT("ammo_cell"), TEXT("Shard Cells"), TEXT("For the Prism and Sunder."), K::Ammo, R::Uncommon, 0.05f, 40, 8 },

			{ TEXT("gad_frag"), TEXT("Shatterglass"), TEXT("Thrown. Explodes on a short fuse."), K::Gadget, R::Common, 0.4f, 4, 70 },
			{ TEXT("gad_shock"), TEXT("Stormjar"), TEXT("Thrown. Stuns machines caught in the burst."), K::Gadget, R::Uncommon, 0.4f, 4, 110 },
			{ TEXT("gad_smoke"), TEXT("Fogpot"), TEXT("Thrown. Machines can't see through the smoke."), K::Gadget, R::Common, 0.4f, 4, 60 },
			{ TEXT("gad_fire"), TEXT("Cinder Flask"), TEXT("Thrown. Leaves a pool of fire."), K::Gadget, R::Uncommon, 0.5f, 4, 95 },
			{ TEXT("gad_decoy"), TEXT("Singing Stone"), TEXT("Thrown. Draws machines to its song."), K::Gadget, R::Common, 0.3f, 4, 55 },
			{ TEXT("gad_ward"), TEXT("Folding Ward"), TEXT("Thrown. Unfolds into cover you can shoot through."), K::Gadget, R::Rare, 1.2f, 2, 180 },

			{ TEXT("heal_bandage"), TEXT("Bandage"), TEXT("Restores 30 health."), K::Heal, R::Common, 0.1f, 5, 30 },
			{ TEXT("heal_medkit"), TEXT("Field Kit"), TEXT("Restores 80 health. Takes a while."), K::Heal, R::Uncommon, 0.6f, 3, 120 },
			{ TEXT("heal_shield"), TEXT("Shield Cell"), TEXT("Restores 50 shield."), K::Heal, R::Common, 0.2f, 5, 60 },
			{ TEXT("heal_stim"), TEXT("Quicksilver"), TEXT("Full stamina and a burst of speed."), K::Heal, R::Rare, 0.1f, 3, 150 },

			{ TEXT("mat_scrap"), TEXT("Scrap Plate"), TEXT("Bent, but honest."), K::Material, R::Common, 0.3f, 20, 8 },
			{ TEXT("mat_gears"), TEXT("Gear Cluster"), TEXT("Still turning, somehow."), K::Material, R::Common, 0.25f, 20, 14 },
			{ TEXT("mat_wire"), TEXT("Copper Wire"), TEXT("Never enough of it."), K::Material, R::Common, 0.1f, 20, 12 },
			{ TEXT("mat_cloth"), TEXT("Oilcloth"), TEXT("Smells of rain and engines."), K::Material, R::Common, 0.1f, 20, 7 },
			{ TEXT("mat_resin"), TEXT("Amber Resin"), TEXT("Sticky. Burns well."), K::Material, R::Uncommon, 0.2f, 20, 22 },
			{ TEXT("mat_shard"), TEXT("Shard Splinter"), TEXT("Warm to the touch."), K::Material, R::Uncommon, 0.15f, 20, 35 },
			{ TEXT("mat_core"), TEXT("Machine Core"), TEXT("It flinches when you hold it."), K::Material, R::Rare, 0.8f, 10, 140 },
			{ TEXT("mat_heart"), TEXT("Colossus Heart"), TEXT("Too heavy to run with. Run anyway."), K::Material, R::Epic, 6.0f, 1, 1600 },
			{ TEXT("mat_crown"), TEXT("Crown Fragment"), TEXT("Malakor will want this back."), K::Material, R::Relic, 2.0f, 5, 3200 },

			{ TEXT("val_coin"), TEXT("Old Coins"), TEXT("Someone still takes them."), K::Valuable, R::Common, 0.1f, 20, 25 },
			{ TEXT("val_astrolabe"), TEXT("Pocket Astrolabe"), TEXT("Points at stars that moved."), K::Valuable, R::Uncommon, 0.4f, 1, 210 },
			{ TEXT("val_canvas"), TEXT("Rolled Canvas"), TEXT("The valley, before."), K::Valuable, R::Rare, 1.5f, 1, 520 },
			{ TEXT("val_idol"), TEXT("Plague Idol"), TEXT("Don't look at it for long."), K::Valuable, R::Rare, 1.8f, 1, 640 },
			{ TEXT("val_chalice"), TEXT("Blood Chalice"), TEXT("Never quite empty."), K::Valuable, R::Epic, 1.6f, 1, 1250 },
			{ TEXT("val_prism"), TEXT("Void Prism"), TEXT("Light goes in."), K::Valuable, R::Relic, 1.0f, 1, 2800 },

			{ TEXT("key_rift"), TEXT("Rift Key"), TEXT("Opens the Crimson Rift, quickly and quietly."), K::Key, R::Rare, 0.1f, 3, 400 },

			{ TEXT("mod_drum"), TEXT("Deep Drum"), TEXT("Weapon mod. 40% larger magazine."), K::Mod, R::Uncommon, 0.4f, 1, 220 },
			{ TEXT("mod_hush"), TEXT("Hushpipe"), TEXT("Weapon mod. Heard from 60% less far away."), K::Mod, R::Rare, 0.4f, 1, 420 },
			{ TEXT("mod_grip"), TEXT("Bone Grip"), TEXT("Weapon mod. Halves recoil and spread."), K::Mod, R::Uncommon, 0.3f, 1, 260 },
			{ TEXT("mod_edge"), TEXT("Shard Edge"), TEXT("Weapon mod. 15% more damage."), K::Mod, R::Rare, 0.3f, 1, 480 },
			{ TEXT("mod_quick"), TEXT("Quickened Pulse"), TEXT("Weapon mod. 30% faster reload."), K::Mod, R::Uncommon, 0.2f, 1, 240 },
		};
		return Table;
	}

	const TArray<FSFWeaponDef>& Weapons()
	{
		//	id, ammo, damage, rpm, mag, reload, range, hip, aim, recoil, pellets, auto, noise, crit, aim FOV, projectile speed, blast, length
		static const TArray<FSFWeaponDef> Table = {
			{ TEXT("wpn_magpie"), TEXT("ammo_light"), 19.f, 380.f, 14, 1.3f, 4500.f, 1.6f, 0.4f, 0.45f, 1, false, 3200.f, 2.0f, 65.f, 0.f, 0.f, 28.f },
			{ TEXT("wpn_chatterbox"), TEXT("ammo_light"), 13.f, 820.f, 32, 1.9f, 4000.f, 2.6f, 1.0f, 0.28f, 1, true, 3600.f, 1.8f, 65.f, 0.f, 0.f, 48.f },
			{ TEXT("wpn_ridgeback"), TEXT("ammo_heavy"), 24.f, 540.f, 26, 2.2f, 8500.f, 2.4f, 0.35f, 0.42f, 1, true, 5200.f, 2.0f, 55.f, 0.f, 0.f, 75.f },
			{ TEXT("wpn_barndoor"), TEXT("ammo_shell"), 11.f, 75.f, 6, 2.6f, 2200.f, 5.0f, 3.6f, 1.8f, 9, false, 5600.f, 1.5f, 70.f, 0.f, 0.f, 70.f },
			{ TEXT("wpn_longwinter"), TEXT("ammo_heavy"), 135.f, 44.f, 5, 3.0f, 20000.f, 6.0f, 0.04f, 3.2f, 1, false, 8500.f, 2.5f, 26.f, 0.f, 0.f, 110.f },
			{ TEXT("wpn_threshold"), TEXT("ammo_heavy"), 21.f, 680.f, 80, 4.6f, 7500.f, 3.8f, 1.1f, 0.36f, 1, true, 6500.f, 1.8f, 62.f, 0.f, 0.f, 95.f },
			{ TEXT("wpn_prism"), TEXT("ammo_cell"), 34.f, 260.f, 16, 2.4f, 9500.f, 2.0f, 0.15f, 0.55f, 1, false, 4000.f, 3.2f, 45.f, 0.f, 0.f, 85.f },
			{ TEXT("wpn_sunder"), TEXT("ammo_cell"), 150.f, 60.f, 4, 3.4f, 9000.f, 1.5f, 0.6f, 2.4f, 1, false, 7000.f, 1.0f, 65.f, 3200.f, 480.f, 80.f },
		};
		return Table;
	}

	const TArray<FSFMachineDef>& Machines()
	{
		using M = ESFMachineKind;
		using L = ESFLootTable;
		//	kind, name, health, speed, sight, half angle, attack range, damage, cooldown, windup, xp, loot, radius, half height, flies, colour
		static const TArray<FSFMachineDef> Table = {
			{ M::Lantern, TEXT("Lantern"), 60.f, 420.f, 3200.f, 40.f, 2600.f, 0.f, 9.f, 2.0f, 20, L::SmallMachine, 45.f, 45.f, true, FLinearColor(1.0f, 0.75f, 0.2f) },
			{ M::Skitter, TEXT("Skitter"), 95.f, 690.f, 2600.f, 70.f, 420.f, 18.f, 1.7f, 0.45f, 30, L::SmallMachine, 45.f, 48.f, false, FLinearColor(0.45f, 0.5f, 0.6f) },
			{ M::Cinderling, TEXT("Cinderling"), 45.f, 640.f, 2200.f, 80.f, 230.f, 48.f, 3.f, 0.75f, 25, L::SmallMachine, 38.f, 40.f, false, FLinearColor(0.9f, 0.25f, 0.05f) },
			{ M::Spindle, TEXT("Spindle"), 280.f, 230.f, 5200.f, 55.f, 5000.f, 36.f, 3.2f, 1.5f, 70, L::LargeMachine, 60.f, 130.f, false, FLinearColor(0.25f, 0.65f, 0.75f) },
			{ M::Mender, TEXT("Mender"), 120.f, 480.f, 2600.f, 80.f, 1300.f, 0.f, 1.f, 0.2f, 45, L::LargeMachine, 45.f, 45.f, true, FLinearColor(0.3f, 0.85f, 0.45f) },
			{ M::Colossus, TEXT("Colossus"), 2400.f, 260.f, 5500.f, 65.f, 4800.f, 46.f, 4.5f, 1.4f, 400, L::Boss, 190.f, 380.f, false, FLinearColor(0.3f, 0.3f, 0.36f) },
			{ M::Malakor, TEXT("Malakor, the Fallen Star"), 3200.f, 500.f, 7000.f, 180.f, 3500.f, 34.f, 2.6f, 0.9f, 900, L::Boss, 90.f, 190.f, false, FLinearColor(0.6f, 0.05f, 0.15f) },
		};
		return Table;
	}

	const TArray<FSFOperativeDef>& Operatives()
	{
		using O = ESFOperative;
		static const TArray<FSFOperativeDef> Table = {
			{ O::Warden, TEXT("Warden"), TEXT("Bulwark"), TEXT("Raises a barrier that stops machines and their fire for 12 seconds. You can shoot through it."), TEXT("+25 shield"), 35.f, 25.f, 1.f, 1.f, 1.f, FLinearColor(0.85f, 0.65f, 0.2f) },
			{ O::Sparkcaller, TEXT("Sparkcaller"), TEXT("Shock Pulse"), TEXT("Stuns every machine nearby for 4 seconds."), TEXT("Reloads 20% faster"), 32.f, 0.f, 1.f, 0.8f, 1.f, FLinearColor(0.2f, 0.6f, 1.f) },
			{ O::Emberwitch, TEXT("Emberwitch"), TEXT("Cinderfall"), TEXT("Hurls a pool of fire that burns for 9 seconds."), TEXT("+10% damage"), 28.f, 0.f, 1.1f, 1.f, 1.f, FLinearColor(1.f, 0.3f, 0.1f) },
			{ O::Stormwright, TEXT("Stormwright"), TEXT("Gale Step"), TEXT("Leaps a long way forward on a gust of wind."), TEXT("+30% stamina"), 14.f, 0.f, 1.f, 1.f, 1.3f, FLinearColor(0.35f, 0.9f, 0.7f) },
		};
		return Table;
	}

	const TArray<FSFRecipe>& Recipes()
	{
		using S = FSFItemStack;
		using R = ESFRarity;
		//	output, inputs, player level
		static const TArray<FSFRecipe> Table = {
			{ S(TEXT("ammo_light"), 60), { S(TEXT("mat_scrap"), 2) }, 1 },
			{ S(TEXT("ammo_heavy"), 40), { S(TEXT("mat_scrap"), 3) }, 1 },
			{ S(TEXT("ammo_shell"), 16), { S(TEXT("mat_scrap"), 2), S(TEXT("mat_resin"), 1) }, 1 },
			{ S(TEXT("ammo_cell"), 16), { S(TEXT("mat_shard"), 2), S(TEXT("mat_wire"), 1) }, 4 },
			{ S(TEXT("heal_bandage"), 2), { S(TEXT("mat_cloth"), 3) }, 1 },
			{ S(TEXT("heal_medkit"), 1), { S(TEXT("mat_cloth"), 4), S(TEXT("mat_resin"), 2) }, 2 },
			{ S(TEXT("heal_shield"), 2), { S(TEXT("mat_wire"), 2), S(TEXT("mat_shard"), 1) }, 1 },
			{ S(TEXT("gad_frag"), 2), { S(TEXT("mat_scrap"), 3), S(TEXT("mat_resin"), 1) }, 1 },
			{ S(TEXT("gad_shock"), 2), { S(TEXT("mat_wire"), 4), S(TEXT("mat_shard"), 1) }, 2 },
			{ S(TEXT("gad_smoke"), 2), { S(TEXT("mat_cloth"), 2), S(TEXT("mat_resin"), 1) }, 1 },
			{ S(TEXT("gad_fire"), 2), { S(TEXT("mat_resin"), 3) }, 2 },
			{ S(TEXT("gad_decoy"), 2), { S(TEXT("mat_gears"), 2), S(TEXT("mat_wire"), 1) }, 1 },
			{ S(TEXT("gad_ward"), 1), { S(TEXT("mat_scrap"), 5), S(TEXT("mat_core"), 1) }, 3 },
			{ S(TEXT("wpn_chatterbox"), 1), { S(TEXT("mat_scrap"), 8), S(TEXT("mat_gears"), 6) }, 1 },
			{ S(TEXT("wpn_ridgeback"), 1, R::Uncommon), { S(TEXT("mat_scrap"), 10), S(TEXT("mat_gears"), 8), S(TEXT("mat_wire"), 4) }, 2 },
			{ S(TEXT("wpn_barndoor"), 1, R::Uncommon), { S(TEXT("mat_scrap"), 12), S(TEXT("mat_gears"), 5) }, 2 },
			{ S(TEXT("wpn_longwinter"), 1, R::Rare), { S(TEXT("mat_gears"), 12), S(TEXT("mat_core"), 2), S(TEXT("mat_resin"), 4) }, 4 },
			{ S(TEXT("wpn_threshold"), 1, R::Rare), { S(TEXT("mat_scrap"), 20), S(TEXT("mat_gears"), 14), S(TEXT("mat_core"), 2) }, 5 },
			{ S(TEXT("wpn_prism"), 1, R::Epic), { S(TEXT("mat_shard"), 16), S(TEXT("mat_core"), 4), S(TEXT("mat_heart"), 1) }, 7 },
			{ S(TEXT("wpn_sunder"), 1, R::Epic), { S(TEXT("mat_scrap"), 24), S(TEXT("mat_core"), 5), S(TEXT("mat_heart"), 1) }, 8 },
			{ S(TEXT("mod_drum"), 1), { S(TEXT("mat_gears"), 6), S(TEXT("mat_scrap"), 4) }, 2 },
			{ S(TEXT("mod_grip"), 1), { S(TEXT("mat_cloth"), 4), S(TEXT("mat_resin"), 3) }, 2 },
			{ S(TEXT("mod_quick"), 1), { S(TEXT("mat_gears"), 5), S(TEXT("mat_wire"), 4) }, 3 },
			{ S(TEXT("mod_hush"), 1), { S(TEXT("mat_cloth"), 8), S(TEXT("mat_core"), 1) }, 4 },
			{ S(TEXT("mod_edge"), 1), { S(TEXT("mat_shard"), 8), S(TEXT("mat_core"), 1) }, 5 },
			{ S(TEXT("key_rift"), 1), { S(TEXT("mat_shard"), 5), S(TEXT("mat_core"), 1) }, 3 },
		};
		return Table;
	}

	const TArray<FSFWorkshopDef>& Workshop()
	{
		using S = FSFItemStack;
		using W = ESFWorkshop;
		static const TArray<FSFWorkshopDef> Table = {
			{ W::PackFrame, TEXT("Pack Frame"), TEXT("+3 backpack slots and +8 kg per level"), { 300, 900, 2200 },
				{ { S(TEXT("mat_cloth"), 6) }, { S(TEXT("mat_cloth"), 12), S(TEXT("mat_scrap"), 8) }, { S(TEXT("mat_resin"), 10), S(TEXT("mat_core"), 1) } } },
			{ W::WardPlating, TEXT("Ward Plating"), TEXT("+15 shield per level"), { 350, 1000, 2400 },
				{ { S(TEXT("mat_scrap"), 8) }, { S(TEXT("mat_scrap"), 16), S(TEXT("mat_shard"), 4) }, { S(TEXT("mat_shard"), 10), S(TEXT("mat_core"), 2) } } },
			{ W::Hearth, TEXT("Hearth"), TEXT("+10 health per level"), { 300, 850, 2000 },
				{ { S(TEXT("mat_cloth"), 5) }, { S(TEXT("mat_resin"), 6) }, { S(TEXT("mat_resin"), 10), S(TEXT("mat_shard"), 6) } } },
			{ W::GunBench, TEXT("Gun Bench"), TEXT("+4% weapon damage per level"), { 500, 1400, 3200 },
				{ { S(TEXT("mat_gears"), 8) }, { S(TEXT("mat_gears"), 14), S(TEXT("mat_core"), 1) }, { S(TEXT("mat_core"), 4), S(TEXT("mat_heart"), 1) } } },
			{ W::ScavengersNose, TEXT("Scavenger's Nose"), TEXT("Better loot from everything you open"), { 400, 1200, 2800 },
				{ { S(TEXT("mat_wire"), 8) }, { S(TEXT("mat_wire"), 14), S(TEXT("mat_shard"), 4) }, { S(TEXT("mat_shard"), 12), S(TEXT("mat_core"), 2) } } },
		};
		return Table;
	}

	const TArray<FSFContractDef>& Contracts()
	{
		using S = FSFItemStack;
		using G = ESFContractGoal;
		using M = ESFMachineKind;
		//	id, name, text, goal, needed, machine, item, credits, xp, reward
		static const TArray<FSFContractDef> Table = {
			{ TEXT("con_first"), TEXT("Come Back"), TEXT("Escape a delve"), G::Escape, 1, M::Skitter, NAME_None, 250, 100, S(TEXT("heal_medkit"), 2) },
			{ TEXT("con_rummage"), TEXT("Rummage"), TEXT("Search 12 containers"), G::Search, 12, M::Skitter, NAME_None, 300, 120, S(TEXT("gad_frag"), 3) },
			{ TEXT("con_vermin"), TEXT("Vermin"), TEXT("Destroy 6 Skitters"), G::KillKind, 6, M::Skitter, NAME_None, 350, 160, S(TEXT("wpn_barndoor"), 1, ESFRarity::Uncommon) },
			{ TEXT("con_lights"), TEXT("Lights Out"), TEXT("Destroy 5 Lanterns"), G::KillKind, 5, M::Lantern, NAME_None, 400, 180, S(TEXT("mod_hush"), 1) },
			{ TEXT("con_splinters"), TEXT("Warm Stones"), TEXT("Bring back 8 Shard Splinters"), G::BringItem, 8, M::Skitter, TEXT("mat_shard"), 500, 200, S(TEXT("key_rift"), 1) },
			{ TEXT("con_embers"), TEXT("Stamp Them Out"), TEXT("Destroy 6 Cinderlings"), G::KillKind, 6, M::Cinderling, NAME_None, 450, 200, S(TEXT("gad_fire"), 4) },
			{ TEXT("con_steady"), TEXT("Steady Hands"), TEXT("Escape 3 delves"), G::Escape, 3, M::Skitter, NAME_None, 700, 300, S(TEXT("mod_grip"), 1) },
			{ TEXT("con_spindles"), TEXT("Cut the Thread"), TEXT("Destroy 5 Spindles"), G::KillKind, 5, M::Spindle, NAME_None, 800, 350, S(TEXT("wpn_longwinter"), 1, ESFRarity::Rare) },
			{ TEXT("con_cores"), TEXT("Still Flinching"), TEXT("Bring back 4 Machine Cores"), G::BringItem, 4, M::Skitter, TEXT("mat_core"), 900, 400, S(TEXT("mod_edge"), 1) },
			{ TEXT("con_surgeons"), TEXT("No Surgeons"), TEXT("Destroy 5 Menders"), G::KillKind, 5, M::Mender, NAME_None, 850, 380, S(TEXT("heal_stim"), 3) },
			{ TEXT("con_giant"), TEXT("Giantfall"), TEXT("Destroy a Colossus"), G::KillKind, 1, M::Colossus, NAME_None, 2000, 800, S(TEXT("wpn_prism"), 1, ESFRarity::Epic) },
			{ TEXT("con_star"), TEXT("The Fallen Star"), TEXT("Destroy Malakor"), G::KillKind, 1, M::Malakor, NAME_None, 5000, 1500, S(TEXT("wpn_sunder"), 1, ESFRarity::Relic) },
			{ TEXT("con_scrapheap"), TEXT("Scrapheap"), TEXT("Destroy 25 machines of any kind"), G::KillAny, 25, M::Skitter, NAME_None, 900, 400, S(TEXT("mat_core"), 2) },
		};
		return Table;
	}

	const TArray<FSFItemStack>& TraderStock()
	{
		using S = FSFItemStack;
		static const TArray<FSFItemStack> Table = {
			S(TEXT("ammo_light"), 60), S(TEXT("ammo_heavy"), 40), S(TEXT("ammo_shell"), 16), S(TEXT("ammo_cell"), 12),
			S(TEXT("heal_bandage"), 1), S(TEXT("heal_medkit"), 1), S(TEXT("heal_shield"), 1),
			S(TEXT("gad_frag"), 1), S(TEXT("gad_smoke"), 1), S(TEXT("gad_decoy"), 1), S(TEXT("gad_shock"), 1),
			S(TEXT("wpn_magpie"), 1), S(TEXT("wpn_chatterbox"), 1), S(TEXT("wpn_ridgeback"), 1), S(TEXT("wpn_barndoor"), 1),
			S(TEXT("mat_cloth"), 1), S(TEXT("mat_scrap"), 1), S(TEXT("mat_gears"), 1), S(TEXT("key_rift"), 1),
		};
		return Table;
	}

	const FSFLootTableDef& Loot(ESFLootTable Table)
	{
		//	rolls, then entries: id, weight, min, max. Order matches ESFLootTable.
		static const TArray<FSFLootTableDef> Tables = {
			// Household
			{ 2, 4, { { TEXT("mat_cloth"), 10.f, 1, 4 }, { TEXT("val_coin"), 8.f, 1, 6 }, { TEXT("heal_bandage"), 6.f, 1, 2 }, { TEXT("mat_wire"), 5.f, 1, 3 },
				{ TEXT("ammo_light"), 6.f, 10, 30 }, { TEXT("val_astrolabe"), 1.6f, 1, 1 }, { TEXT("val_canvas"), 0.6f, 1, 1 }, { TEXT("val_idol"), 0.4f, 1, 1 }, { TEXT("gad_decoy"), 2.f, 1, 1 } } },
			// Industrial
			{ 2, 4, { { TEXT("mat_scrap"), 10.f, 2, 5 }, { TEXT("mat_gears"), 8.f, 1, 4 }, { TEXT("mat_wire"), 7.f, 1, 4 }, { TEXT("mat_resin"), 5.f, 1, 3 },
				{ TEXT("mat_core"), 0.8f, 1, 1 }, { TEXT("gad_fire"), 1.5f, 1, 1 }, { TEXT("mod_drum"), 0.6f, 1, 1 }, { TEXT("mod_grip"), 0.6f, 1, 1 }, { TEXT("mod_quick"), 0.6f, 1, 1 } } },
			// Arsenal
			{ 2, 4, { { TEXT("ammo_light"), 8.f, 20, 50 }, { TEXT("ammo_heavy"), 8.f, 15, 40 }, { TEXT("ammo_shell"), 5.f, 6, 14 }, { TEXT("ammo_cell"), 2.f, 4, 12 },
				{ TEXT("wpn_magpie"), 2.5f, 1, 1 }, { TEXT("wpn_chatterbox"), 2.f, 1, 1 }, { TEXT("wpn_ridgeback"), 1.4f, 1, 1 }, { TEXT("wpn_barndoor"), 1.4f, 1, 1 },
				{ TEXT("wpn_longwinter"), 0.5f, 1, 1 }, { TEXT("wpn_threshold"), 0.4f, 1, 1 }, { TEXT("gad_frag"), 3.f, 1, 2 }, { TEXT("gad_shock"), 2.f, 1, 2 },
				{ TEXT("gad_ward"), 0.8f, 1, 1 }, { TEXT("mod_hush"), 0.4f, 1, 1 }, { TEXT("mod_edge"), 0.4f, 1, 1 } } },
			// Medical
			{ 2, 3, { { TEXT("heal_bandage"), 10.f, 1, 3 }, { TEXT("heal_medkit"), 4.f, 1, 1 }, { TEXT("heal_shield"), 5.f, 1, 2 }, { TEXT("heal_stim"), 1.5f, 1, 1 }, { TEXT("mat_cloth"), 5.f, 1, 3 } } },
			// Crystal
			{ 1, 3, { { TEXT("mat_shard"), 10.f, 1, 3 }, { TEXT("ammo_cell"), 3.f, 4, 10 }, { TEXT("key_rift"), 1.f, 1, 1 }, { TEXT("val_prism"), 0.25f, 1, 1 }, { TEXT("val_chalice"), 0.4f, 1, 1 } } },
			// SmallMachine
			{ 1, 2, { { TEXT("mat_scrap"), 8.f, 1, 3 }, { TEXT("mat_gears"), 6.f, 1, 2 }, { TEXT("mat_wire"), 6.f, 1, 2 }, { TEXT("mat_shard"), 2.f, 1, 1 }, { TEXT("ammo_light"), 3.f, 8, 20 } } },
			// LargeMachine
			{ 2, 3, { { TEXT("mat_core"), 4.f, 1, 1 }, { TEXT("mat_gears"), 6.f, 2, 4 }, { TEXT("mat_shard"), 5.f, 1, 3 }, { TEXT("ammo_heavy"), 4.f, 10, 25 }, { TEXT("ammo_cell"), 2.f, 4, 10 } } },
			// Boss
			{ 5, 7, { { TEXT("mat_core"), 6.f, 1, 3 }, { TEXT("mat_shard"), 6.f, 3, 6 }, { TEXT("val_chalice"), 1.f, 1, 1 }, { TEXT("val_prism"), 0.7f, 1, 1 }, { TEXT("wpn_prism"), 0.6f, 1, 1 },
				{ TEXT("wpn_sunder"), 0.6f, 1, 1 }, { TEXT("mod_edge"), 1.f, 1, 1 }, { TEXT("mod_hush"), 1.f, 1, 1 } } },
		};
		return Tables[static_cast<int32>(Table)];
	}

	const FSFItemDef* FindItem(FName Id)
	{
		return Items().FindByPredicate([Id](const FSFItemDef& Def) { return Def.Id == Id; });
	}

	const FSFWeaponDef* FindWeapon(FName Id)
	{
		return Weapons().FindByPredicate([Id](const FSFWeaponDef& Def) { return Def.Id == Id; });
	}

	const FSFMachineDef& Machine(ESFMachineKind Kind) { return Machines()[static_cast<int32>(Kind)]; }

	const FSFOperativeDef& Operative(ESFOperative Who) { return Operatives()[static_cast<int32>(Who)]; }

	const FSFContractDef* FindContract(FName Id)
	{
		return Contracts().FindByPredicate([Id](const FSFContractDef& Def) { return Def.Id == Id; });
	}

	FString DisplayName(const FSFItemStack& Stack)
	{
		const FSFItemDef* Def = FindItem(Stack.Id);
		if (!Def)
		{
			return TEXT("Unknown");
		}
		FString Name = Def->Name;
		if (Def->Kind == ESFItemKind::Weapon)
		{
			Name = RarityName(Stack.Rarity) + TEXT(" ") + Name;
			if (const FSFItemDef* ModDef = FindItem(Stack.Mod))
			{
				Name += TEXT(" + ") + ModDef->Name;
			}
		}
		if (Stack.Count > 1)
		{
			Name += FString::Printf(TEXT(" x%d"), Stack.Count);
		}
		return Name;
	}

	FString RarityName(ESFRarity Rarity)
	{
		static const TArray<FString> Names = { TEXT("Common"), TEXT("Uncommon"), TEXT("Rare"), TEXT("Epic"), TEXT("Relic") };
		return Names[static_cast<int32>(Rarity)];
	}

	FString ConditionName(ESFCondition Condition)
	{
		static const TArray<FString> Names = { TEXT("Clear Skies"), TEXT("Fog Bank"), TEXT("Nightfall"), TEXT("Shardstorm"), TEXT("Malakor's Hunt") };
		return Names[static_cast<int32>(Condition)];
	}

	FString ConditionBlurb(ESFCondition Condition)
	{
		static const TArray<FString> Blurbs = {
			TEXT("Nothing unusual. Enjoy it."),
			TEXT("Machines see half as far. So do you."),
			TEXT("Dark, and richer loot for those who stay."),
			TEXT("Crystal falls from the sky. Watch for the glow, then loot what lands."),
			TEXT("Something is walking the valley, and it knows you're here.")
		};
		return Blurbs[static_cast<int32>(Condition)];
	}

	FString ThreatName(ESFThreat Threat)
	{
		static const TArray<FString> Names = { TEXT("Scout"), TEXT("Standard"), TEXT("Nightmare") };
		return Names[static_cast<int32>(Threat)];
	}

	FLinearColor RarityColor(ESFRarity Rarity)
	{
		static const TArray<FLinearColor> Colors = {
			FLinearColor(0.72f, 0.72f, 0.70f), FLinearColor(0.35f, 0.75f, 0.40f), FLinearColor(0.30f, 0.58f, 0.95f),
			FLinearColor(0.72f, 0.40f, 0.92f), FLinearColor(1.0f, 0.62f, 0.15f)
		};
		return Colors[static_cast<int32>(Rarity)];
	}
}
