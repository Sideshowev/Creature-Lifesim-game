# Report 0120: the open valley

## Done

- `SimOpenValley.h/.cpp`: the new layout, and `IsCottage`.
- `SimCreatureGenes.h`, `SimNumberGenes.h`: sight starts at 18 metres (was 12)
  and may go from 9 to 24 (was 9 to 16).
- `SimValleyActor.cpp`: new worlds use the open valley. Wild ground, cottage
  floors, meadows without gaps.
- `SimGameMode.cpp`, `SimCaretakerPawn.cpp`: the first view, and a camera that
  can go 90 metres out (was 60).
- `SimOpenValleyTests.cpp`: five tests.

Claude wrote this code, not the local model: the layout came straight out of
the trials.

## Not done

- Cottages have no walls or roofs yet. There are no tree houses.

## Build

`Rebuild.bat`: `Result: Succeeded`. 102 warnings, all C4251, the kind the
project already had (88 before this job).

## Tested

- `run-tests.ps1`: 226 run, 0 failed.
- Trials of 24 hours outside the project, on a copy with the same layout. With
  18 metres of sight, three worlds of six wembits and three of sixteen: nobody
  died, lowest health 0.98. Sixteen were hungry about 4% of the time, against
  6.5% with 12 metres.
- Meadows half as big again: sixteen wembits were hungry 17 to 38% of the time,
  and one died. Not used.
- In the game: 10 places, 14 plants, 6 eggs. At 2.25 hours all six were alive
  and outside the nursery, with 46 pieces of food about. The camera reached
  90 metres east. `0120.png` shows dawn, noon, from above, and midnight.
- Not tested: a saved world from before this job opened in this build, births
  in the new valley, thirty wembits, and a person playing it.

## For you to try

Press F5 and start a new world. Worlds you already have keep the old valley,
and the wembits in them keep their old eyes.

## Questions

None.
