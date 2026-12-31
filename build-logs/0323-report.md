# Job 0323: asleep in the bed, not over its edge

## Done

- `SimWembitActor.cpp`: a sleeper is placed in the bed by the middle of its body. If another sleeps there it tries the
  other sides of the bed, up to eight. One that lies already keeps its side.

## Not done

- Two asleep in one bed did not happen in the films, so the search for another side was not seen at work.
- An awake wembit can still stand at the bed so close that it overlaps with the sleeper.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0323.txt`.

## Tested

- 287 tests, 0 failed.
- Centimeters from the middle of a bed to the head bone of its sleepers. A bed reaches 60.

  | body | before | after |
  |---|---|---|
  | new | up to 62 | up to 37 |
  | old | not measured | up to 38 |

- Pictures of the new bodies in three beds: all of the body is over the bed.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
