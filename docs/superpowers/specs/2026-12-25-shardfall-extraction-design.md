# Shardfall: Extraction — design

**Status:** approved in chat ("sounds right, add more options than the bare bones and run with it").

## Intent
A third-person co-op extraction shooter for 1–4 players, in Unreal Engine 5 with C++. The feeling to
protect: *do I grab one more thing, or leave now?* It is an original game set in the world of Shardfall
Survivors. It shares a genre with other extraction shooters, not their names, places, machines, art or maps.

## Goals
- Compile a fresh checkout, press Play and get a full loop: hideout → delve → loot → escape or die → hideout.
- Playable alone, and by friends over LAN or direct IP.
- Numbers easy to find and change; rules testable without opening the editor.

## Non-goals (for now)
Fighting other players, dedicated servers, matchmaking, anti-cheat, final art, gamepad support.

## Anti-goals
- A player who loses everything must never be stuck: there is always a free starter kit.
- A crash must never eat gear: an unfinished delve returns the loadout.

## The loop
1. **Hideout** (menu): choose a delver, pack a loadout, craft, trade, upgrade, take contracts.
2. **Delve:** 15 minutes in a valley generated from a seed. Search containers, fight or avoid machines.
3. **Leave** through a gate. When the clock hits zero the valley collapses and anyone left inside is lost.
4. Escape and keep everything. Die and keep only the two safe-pocket slots.

## Content
| Area | In this version |
|---|---|
| Delvers | Warden (barrier), Sparkcaller (stun pulse), Emberwitch (fire pool), Stormwright (gale leap) |
| Weapons | Pistol, SMG, rifle, shotgun, sniper, machine gun, crystal rifle, launcher; 5 rarities; 5 mods |
| Gadgets | Frag, shock, smoke, fire, decoy, barrier |
| Healing | Bandage, medkit, shield cell, stim |
| Machines | Lantern (spotter), Skitter (hunter), Cinderling (exploder), Spindle (beam), Mender (repairs others), Colossus (giant), Malakor (boss) |
| Conditions | Clear, fog bank, nightfall, shardstorm, Malakor's hunt |
| Threat | Scout, Standard, Nightmare |
| Gates | Two Sanctuary Gates (free, loud, 45 s) and one Crimson Rift (needs a key, quiet, 8 s) |
| Hideout | Stash, 5 workshop upgrades, crafting, trader, contracts |
| Co-op | Drop-in, downed state and revive, pings |

## Approaches considered
1. **Unreal's Lyra sample or the Gameplay Ability System.** Powerful, but a lot to learn before changing anything.
2. **Blueprint only.** Friendly, but binary files can't be written or reviewed outside the editor.
3. **C++ project with no binary assets (picked).** The valley, bodies, menus and sounds are all made in code,
   so the game runs straight after compiling. Art replaces the primitives later.

## Technical decisions
- Unreal 5.8, one module (`Shardfall`). Uses the Enhanced Input plugin.
- One map does everything. The hideout is a menu; a delve is spawned into the world and removed afterwards.
- The server owns machines, loot, health and the clock. Each client reports its own bullet hits and the
  server sanity-checks them. That feels right for friends and is *not* cheat-proof.
- Each player's save lives on their own PC.
- `Rules/` has no actors in it: inventory, loot, damage, gates, contracts, valley layout. It is unit tested.
