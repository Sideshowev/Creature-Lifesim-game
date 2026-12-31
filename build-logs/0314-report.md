# Job 0314: scratching an ear, not an eye

## Done

- `SimWembitAnim.cpp`: to scratch an ear one hand lies on the side of the head below it, as high as the arm gets it,
  with the fingers back to the ear. The fixed angles of that arm are gone. The head tilts 20 degrees to the hand
  instead of 15.
- `SimWembitAnim.h`: `GripEar` says which hand it is, and `TempleIn` how much narrower each head is there: 2.2 cm for
  the russet and 0.6 cm for the cream one.

## Not done

- If a wembit went from washing its face straight to scratching, the hands would change their place at once. It
  was not looked at whether that happens.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0314.txt`.

## Tested

- 287 tests, 0 failed.
- Pictures from several sides: the left ear on both new bodies, the right ear on all three. The hand is below the
  ear and the eyes are free. They were taken before the last change of `TempleIn` (1.7 to 2.2 and 0.2 to 0.6 cm).
- Distance of the scratching palm from the skin at full strength, middle of about 20 readings, right ear: cream
  0.54 cm, russet 0.64 cm on the full rebuild. Old body, two wembits, just before it: 0.24 and 0.30 cm.
- Before, the cream one had 1.8 cm. The russet one had 0.3 to 0.7 cm, but from its face before the eye.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
