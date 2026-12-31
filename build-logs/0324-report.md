# Job 0324: awake wembits keep off a sleeper's body

## Done

- `SimWembitActor.h/.cpp`: `ToBody` gives the way from a sleeper's feet to the middle of its body. Awake wembits keep
  away from that place, and a sleeper on the ground keeps its body off fruit and toys.

## Not done

- A slight touch of up to 4 cm remains in some moments.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0324.txt`.

## Tested

- 287 tests, 0 failed.
- The film of nine ordinary moments, 39 pairs of an awake wembit within 90 cm of a sleeper. "Touch" means the trunks
  are nearer than 9 cm for the awake and 12 cm for the sleeping one, at a scale of 1.

  | body | touching before | deepest before | touching after | deepest after |
  |---|---|---|---|---|
  | new | 8 | 21 cm | 2 | 4 cm |
  | old | not measured | not measured | 8 | 4 cm |

- No pictures were looked at for this job.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
