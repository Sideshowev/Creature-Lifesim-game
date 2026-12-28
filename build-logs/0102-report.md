# Brief 0102 Report

Written by the reviewer (Claude), who also ran everything below. The local model wrote most of the code but no report.

## Done

- `SimValleyActor.h`: the class from the brief. Written by the local model. The reviewer added four private members: two timers and two flags, for the log line and the screenshot.
- `SimValleyActor.cpp`: loads the shapes, builds the valley, draws it every frame, writes the log line and handles `-SimShot`. Written by the local model from the reviewer's work sheets, over several rejected tries. The reviewer then corrected these by hand:
  - The body and nose were drawn without their rotation, so no wembit would have turned.
  - Two leftover pairs of braces in `Tick`, some indentation, and missing braces round one-line `if` bodies.
- `SimGameMode.h`: typed out by the reviewer from the brief.
- `SimGameMode.cpp`: written by the local model. The reviewer removed one unused variable, added braces and fixed indentation.
- `build-logs/0102.png`: the picture from the first `-SimShot` run, 1280 x 720.

No module, asset, map or project setting was changed.

## Not done

- Nothing in the brief was skipped.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0102.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in `SimWorld.h`, `SimPlay.h` and `SimShelf.h`. This is the same number as in `build-logs/0101.txt`. None are in the new files.

## Tested

- **Game run with `-SimShot`, 1280 x 720:** ended by itself with exit code 0. The log has 15 `LogSimValley` lines, and the number living goes 0, 1, 2, 3, 4 while the eggs go from 6 to 2.
- **The picture** shows the ground of three areas and a corner of the fourth, plants, fruit, toys, beds, two eggs and four wembits, in their own colours.
- **Second run with `-SimShot`, 3840 x 2160:** also ended by itself with exit code 0. At this size the noses can be seen on two of the wembits. In the 1280 x 720 picture they are too small to make out.
- **`run-tests.ps1`:** `SimCore tests: 221 run, 0 failed`, `Result: Succeeded`.
- Both game runs were made before the last edit, which only added braces, a blank line and indentation. The full rebuild was made after it. The game was not run again.

## For you to try

- Whether wembits glide and do not hop. The code draws them at `GetCreaturePose`, as the brief asks, but still pictures cannot show movement, and nobody has watched it.
- Flying about with the keyboard and mouse.

## Questions

1. **East and west look swapped.** With X to X and Y to Y, as the brief says, the valley is a mirror image of a map with north up: looking north, the Terraces are on the left, though the simulation calls them east of the Cradle. Unreal's axes are left-handed. Nothing breaks, but it should be decided before scenery is made. Turning it round means a change of sign in `ToUnreal`, in `ToSim` and in every facing.
2. **Hatchlings look smaller than the eggs they came from.** Their size comes from their genes, and the egg's size is fixed in the brief's table. It may be worth making the egg smaller.
3. **The nose hardly shows.** With the brief's sizes, most of the cone is inside the body.
