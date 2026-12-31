# Job 0331: a mouth for the Snaggle

## Done

- `SK_Snaggle`: cut along the lip line, with a pocket, a tongue and ten blunt teeth, and the shape `mouth_open`. 40,223
  points, before 37,590. The shading of the fur was carried over. New: `MI_Snaggle_Mouth`, `_Tongue`, `_Teeth`.
- `SimSnaggleActor`: `ShowMouth` and `SayWhereItsJawsAre`.
- `SimValleyActor`: `SetSnaggleMouth` and `FindInMouth` give a point between the jaws and the way out of the mouth.
  `SetSnaggleYaw` had no other use and is gone.
- `SimEggActor`: an egg is held by its thin end, 7 cm deep at full size. `SimGrowthActor`: fruit is held in the jaws.
  `SimWembitActor`: only the call changed.
- `M_Snaggle` and five materials of the new wembits (`Bare`, `Eye`, `Hard`, `Lid`, `Skin`) are marked for use on shapes
  that change. The game's log had warned about it for the wembits since their mouths and faces came.

## Not done

- The Snaggle has no simpler versions for far away yet.
- The tusks do not move with the jaw.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0331.txt`. The materials were marked after it. No code changed after it.

## Tested

- 287 tests, 0 failed.
- Bones of the new model against the old one: none moved or turned.
- Films at 1920 x 1080 of all ten things it does. Seen: the growl, the egg in its mouth, and the mouth shut without a
  seam. The yawn and one more growl were seen with the pose set by a test script.
- No bone leaves its place in any of the ten, and planted paws do not slide (95 % of frames at 0).
- The log of the last film no longer warns about materials.
- Not seen: a bite and chewing from near by day, and fruit in its jaws.
- The model files were checked for user names and folder paths. The last film was made with the checked files.
- No finished build of the game was made. The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
