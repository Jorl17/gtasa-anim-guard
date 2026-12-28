# Animation Guard

Fixes a crash that can happen when the last animation of a person or an object is removed, for example while someone is dying. Nothing else in the game changes.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.AnimGuard.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Animation Guard`, and copy `AppRecipes.AnimGuard.asi` into it.
4. Start the game. Then open `AppRecipes.AnimGuard.log`, which is in the same folder. The line `1.0.1 on.` means that the add-on works.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** In each frame, `RpAnimBlendClumpUpdateAnimations` (`0x4D34F0`) first moves all animations of a model forward, and animations that have faded out are removed there. Then the bones are posed from the animations that are left. A model without an animation is skipped at the start of this function, but there is no check for a model whose last animation is removed inside it. The code then reads through a null pointer at `0x4D1750`, and the game crashes.

**The fix.** We add the missing check between the two steps. When no animation is left, we skip the bones, and the model stays in the last pose for that frame. From the next frame on, the check at the start of the function is enough.

We write a line to the log for each model that we skip, up to 200 lines.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x4D360E` | `END_OF_LIST` | mov dword ptr [esp + ebx*4 + 0x1C], 0, where ebx is the number of animations |
| `0x4D3616` | `AFTER_LIST` | the bones are posed from here |
| `0x4D3715` | `AFTER_BONES` | the times of the animations are advanced from here |
| `0xB74490` | `PED_POOL` | the list of all people, which we read only for the log |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test runs the animation update from your own `gta_sa.exe` on a small model, without starting the game:

    test_anim_guard.exe <gta_sa.exe> crash
    test_anim_guard.exe <gta_sa.exe> skip
    test_anim_guard.exe <gta_sa.exe> normal

`crash` runs the code of the game without our change and reports the crash. `skip` does the same with our change. `normal` is a model whose animation is not removed.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
