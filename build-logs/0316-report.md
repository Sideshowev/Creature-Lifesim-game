# Job 0316: hands on another wembit's back

## Done

- `SimWembitActor.cpp` (`HoldsClose`): the round shape for the hands narrows toward the shoulders of the one held.
- `SimWembitAnim.h/.cpp`: `TorsoNarrows` says by how much: 0.9 cm for the old body, 1.1 for the russet and 1.35 for
  the cream one, at size 1.

## Not done

- Hands that lie in the middle of a partner's body instead of near the shoulders are still 1.2 to 1.3 cm off the
  cream one. This was a small part of the readings.
- A touch or a push at another wembit uses the shape as it was.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0316.txt`.

## Tested

- 287 tests, 0 failed.
- Distance from the palm to the other's fur, averages for each part of the body, new look, in cm:

  | | Before | After |
  |---|---|---|
  | Partners, near the shoulders | 1.7 to 2.8 | 0.7 to 0.9 |
  | A baby's hands on its parent | 1.3 to 2.3 | 0.3 to 0.7 |
  | A parent's hands on its baby | 0.5 to 1.1 | 0.2 to 0.4 |

- Old look, after only (values of the old body did not change since): 0.2 to 0.9 cm, one short spell of 1.4.
- Pictures from six sides, new look, taken with 0.9 cm for every body. No hand was seen to float. No pictures were
  looked at with the final values.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
