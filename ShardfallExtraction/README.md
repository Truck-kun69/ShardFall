# Shardfall: Extraction

A co-op extraction shooter for 1–4 players, set in the world of Shardfall. It's an original game: its own world, machines, places and gear.
Everything you see is made of simple shapes built in code, so there is no art to download yet.

> **Status:** written without access to Unreal, so it has not been compiled or played in the real engine yet.
> The rules are tested. Expect to fix a few compile errors the first time; paste them to Claude.

## First run

1. Install **Unreal Engine 5.8** from the Epic Games Launcher.
2. Install **Visual Studio 2022 (17.14 or newer)** or **Visual Studio 2026**. In its installer tick:
   - *Desktop development with C++*
   - *Game development with C++*, and inside it *Windows 11 SDK* and *Unreal Engine installer*
   - *.NET desktop development*
3. Double-click `Shardfall.uproject`. When it offers to rebuild missing modules, choose **Yes**. The first build is slow.
   - Different Unreal version? Right-click the file, choose **Switch Unreal Engine version**, and pick yours.
   - "Could not be compiled"? Right-click the file, choose **Generate Visual Studio project files**, open the solution and press
     **Ctrl+Shift+B**. The Output window shows the real error.
4. Press **Play**. The editor's level looks empty and black. That's right: the valley is built when you deploy.

## Controls

| | | | |
|---|---|---|---|
| Move | WASD | Ability | Q |
| Sprint | Shift | Throw gadget | G |
| Roll | Ctrl | Next gadget | X |
| Jump | Space | Heal | H |
| Crouch | C | Use, loot, revive | E (hold) |
| Fire / aim | Mouse left / right | Strike | V |
| Reload | R | Lamp | F |
| Swap weapon | 1, 2 or wheel | Ping | T |
| Backpack | Tab | Pause | P (or Esc outside the editor) |

## Playing with friends

Hideout > **Friends** > *Host a game*. Friends type your address and press *Join*. Over the internet, forward UDP port 7777 on your router.
To test alone: the arrow beside Play > *Number of Players: 2*, *Net Mode: Play As Listen Server*.

## Where to change things

| To change | Look in |
|---|---|
| Delve length, loot luck, machine toughness | Project Settings > Game > Shardfall |
| Weapons, items, machines, recipes, contracts, prices | `Source/Shardfall/Rules/SFCatalog.cpp` |
| The valley's layout and places | `Source/Shardfall/Rules/SFValley.cpp` |
| How machines think and look | `Source/Shardfall/Machines/SFMachine.cpp` |
| Keys | `SetupInputComponent` in `Source/Shardfall/Player/SFPlayerController.cpp` |
| HUD / menus | `Source/Shardfall/UI/` |
| Conditions, waves, results | `Source/Shardfall/World/SFGameMode.cpp` |

## Checking the code without Unreal

```bash
python3 Tools/OfflineCheck/check.py
```

Needs `clang++`. It compiles every file against small stand-ins for Unreal's classes and runs the rule tests. It catches typos and broken
rules, but only a real Unreal build proves the project compiles. The same tests run inside the editor: Tools > Test Automation > *Shardfall*.

## Known limits

- Each player's game reports its own hits and keeps its own save. Fine with friends, not safe against cheaters.
- The ground is flat, and machines steer around walls by feel, so they can get stuck.
- Mouse and keyboard only.
