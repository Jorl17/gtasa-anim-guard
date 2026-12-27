# Animation Guard

Stops a crash in the animation update of the game.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Animation Guard/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.AnimGuard.asi 1.0.1: prevents a crash in the animation update of GTA San Andreas 1.0 US.

In RpAnimBlendClumpUpdateAnimations (0x4D34F0) the game first advances every animation of a ped or an object, which
can remove animations that have faded out. It then poses the bones from the animations that are left. The game skips
a model that has no animations when the update starts, but not one that loses its last animation during the update.
In that case it reads through a null pointer at 0x4D1750 and crashes. A dying ped can get into this state.

We add the missing check after the first step. When there is nothing to pose from, we skip the bones, so the model
keeps its last pose for that frame. In the next frames the check of the game itself is enough.

Each skipped model is in AppRecipes.AnimGuard.log, next to the .asi, up to MAX_LINES lines.

## Addresses

What we read, call or change in `gta_sa.exe` 1.0 US, with the names from the source:

| Address | Name | |
|---|---|---|
| `0x4D360E` | `END_OF_LIST` | mov dword ptr [esp + ebx*4 + 0x1C], 0, where ebx is the number of animations |
| `0x4D3616` | `AFTER_LIST` | the bones are posed from here |
| `0x4D3715` | `AFTER_BONES` | the times of the animations are advanced from here |
| `0xB74490` | `PED_POOL` |  |

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_anim_guard.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
