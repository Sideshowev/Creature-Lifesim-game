# Job 0326: tired wembits yawn

## Done

- `SimWembitActor.h/.cpp`: a tired, awake wembit yawns every 11 to 26 seconds, for 2.6 seconds. The first comes 2 to 9
  seconds after it gets tired.
- `SimWembitAnim.h/.cpp`: `Yawn`: the head goes back 17 degrees, the back 5, the ears go up a little.
- `0325-report.md`: corrected with what was seen since.

## Not done

- Seeing another yawn does not make a wembit yawn.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0326.txt`.

## Tested

- 287 tests, 0 failed.
- A film of one tired cream wembit and one russet one, about 12 seconds each: the cream one yawned with its mouth fully
  open, and the russet one had just begun when the film ended.
- The old body was not filmed.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
