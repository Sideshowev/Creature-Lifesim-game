# Job 0327: fur on the eyelids, and eyes that shut fully

## Done

- `T_NewWembit_LidFur`: short fur that repeats, drawn by our own script. 1024 points wide, 2 MB.
- `M_NewWembit_Lid`: lays it over the lids by where a point is on the body at rest, seen from ahead, so it moves with
  the lid. `MI_*_Blink` and `MI_*_Lid` use it, with lighter and warmer colors.
- `SimWembitAnim.h/.cpp`: `LidsPast`: shut, the lower lid turns 32 % farther than in the blink (cream 55 %) and the
  upper one 6 % less (cream 15 %).

## Not done

- The fur on the lids is painted, not made of hairs as on the rest of the face.
- A thin dark arc remains above the upper lid of the cream one. The lid would have to be made longer.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0327.txt`.

## Tested

- 287 tests, 0 failed.
- Close pictures of both coats, open, half shut, shut and yawning, at 1920 x 1080: no eye shows between shut lids.
- Not looked at: sleepers in lamplight, dark or gray coats, and the old body.
- The model files were checked for user names and folder paths, and the film was made after that.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
