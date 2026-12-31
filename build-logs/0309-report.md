# Job 0309: the Snaggle on its own legs

## Done

- `SK_Snaggle`, `SK_Snaggle_Skeleton`: twelve new leg bones (`thigh_*`, `shin_*`, `paw_*`) in place of eight old
  ones. The legs hung from the root before, so the body could lift off them. Its shape is unchanged.
- `SimSnaggleAnim.h/.cpp`: the legs bend at hip and knee (`SetPaws`). To look bigger it now stands up tall on its
  legs instead of swelling.
- `SimSnaggleActor.h/.cpp`: `PlacePaws` keeps each paw where it was set down. The bones now move after the body in
  the same frame. They were one frame behind before.
- `SimSnaggle.cpp`: it stops 0.88 m from a fruit instead of 1.1 m. For a bite it leans ahead over its front paws.

## Not done

- Its breath still makes its body 1.8 % bigger, and 3.5 % when it sleeps. That is meant.
- Its model has no simpler versions for a distance yet.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0309.txt`.

## Tested

- 287 tests, 0 failed. Behavior checks: 16 run, 0 failed.
- A first try, to stop 0.78 m from a fruit, failed the test about fruit at the foot of a plant, so it was given up.
- Measured in every frame of nine things it does (walking, standing, leaving, charging, eating, playing, sleeping,
  warning, carrying an egg):

  | | Before | Now |
  |---|---|---|
  | Farthest a bone leaves its place | 15.6 cm | 0.0 cm |
  | Most that its body swells | 13.4 % | 3.5 % (breath in sleep) |
  | Slide of a paw on the ground, middle frame | up to 21 cm/s | 0.0 cm/s |
  | The same, in 95 of 100 frames at most | up to 251 cm/s | 0.0 cm/s, when warning 2.8 cm/s |

  Both were measured with the same limit: a paw counts as on the ground when its ankle is within 0.02 cm of its
  lowest. Single frames in which a paw is just being set down still count as sliding, up to 316 cm/s.
- After the full rebuild one comment in `SimSnaggleActor.h` was moved. Nothing else changed.
- The model files were searched for user names and folder paths: none.
- Not tested: walking on beds and up slopes, and whether its mouth reaches an egg on the ground before the egg
  is in its mouth.

## Questions

- None.
