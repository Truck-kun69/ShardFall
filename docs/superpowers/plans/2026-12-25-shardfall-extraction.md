# Shardfall: Extraction Implementation Plan

**Goal:** a complete, playable greybox extraction loop in Unreal C++ with no binary assets.
**Architecture:** pure rules (`Rules/`) tested offline; thin replicated actors on top; Canvas HUD and Slate menus.
**Spec:** `docs/superpowers/specs/2026-12-25-shardfall-extraction-design.md`

## Global constraints
- Unreal 5.8 C++; no `.uasset` or `.umap` files needed to play. Original names and shapes only.
- No local variable may shadow a member (newer Unreal build settings treat that as an error).

## Review focus
1. Leaving with nothing equipped → the starter kit is issued, never an empty-handed delve.
2. Game closes mid-delve → loadout returns to the stash exactly once.
3. Picking up more than fits → the remainder stays on the ground, nothing vanishes.
4. A client sends a bad loadout → unknown items dropped, counts clamped.
5. Any seed → gates and starts are never inside a wall.

## Tasks
- [x] **1. Skeleton:** `.uproject`, targets, build file, config, git rules.
- [x] **2. Rules:** `SFTypes.h`, `SFCatalog`, `SFRules`, `SFValley`, tests for every review-focus line.
- [x] **3. World:** valley builder, containers, pickups, gates, fields, projectiles, effects, sound.
- [x] **4. Player:** delver, health, inventory, weapons, controller, input.
- [x] **5. Machines:** seven kinds on one state machine.
- [x] **6. Delve flow:** game mode, game state, conditions, waves, results.
- [x] **7. Interface:** HUD, hideout, backpack, pause.
- [x] **8. Offline check:** compile every file against a stand-in for Unreal and run the rule tests.
- [ ] **9. First real compile and playtest on a PC with Unreal.** Cannot be done in the cloud session.
- [ ] **10. Tune the feel, then replace primitives with art.**
