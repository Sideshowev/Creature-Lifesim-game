# Report 0187: not through things

## Done

- `SimWembitActor.h/.cpp`: `FindWayRound` and `AsideStep`.
- The same files, a fault of job 0186: one that fell asleep at the edge of a bed sometimes stayed half inside it, because the
  place in the bed was worked out in the first frame only. It is worked out again when its place in the world changes.

## What was measured

- 12 games of 45 hours, before the change. Each wembit walks over a fruit about 4 times an hour, over a ball about 0.4 times,
  and through another wembit about 4.5 times. Of all wembit time 0.2 to 0.3 % is spent asleep on a fruit.
- Plants, gadgets, hazards and eggs: hardly ever.

## Not done

- The Snaggle still walks over fruit, 0.6 to 0.9 % of its time. It is big enough to hide most of it.
- A wembit may come up to 45 cm from where the world has it. Close to a wall that could put it into the wall. This was not
  looked for.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0187.txt`.

## Tested

- All 280 tests: 0 failed. They do not cover this change, which is drawing only.
- The 16 behaviour checks were not run, because the simulation is the same as in 0186.
- Filmed with the world paused and the wembits moved by the script at 0.9 m/s: over a fruit, over a ball, past one that
  stands, past one that sleeps, two that meet, one asleep at a fruit and one at a ball. All go round or lie beside it.
- Filmed live: a wembit past a fruit, a real walk across a bed, and four real sleepers at the edge of a bed. All four lie on
  it. The live search for one asleep on a fruit found none.
- Judged from still pictures by the one who made it.

## Questions

- None for this job.
