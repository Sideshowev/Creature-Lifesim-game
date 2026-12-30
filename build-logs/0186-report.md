# Report 0186: onto the bed

## Done

- `SimValleyActor.h/.cpp`: `FindBedUnder`, how high a creature stands on a bed.
- `SimWembitActor.h/.cpp`: the step up, and `BedStep`, the way from the edge into the bed.
- `SimSnaggleActor.cpp`: the step up.

## How it was chosen

- Nine ordinary moments were filmed: morning, noon, dusk, night and dawn, out of doors and in, busy spots and lone wembits,
  close and from the follow camera. A wembit with its legs inside a bed was the one thing that looked plainly wrong.
- In 12 games of 45 hours each wembit walks into a bed about 3 times an hour. With 15 of them that is about 45 times an hour
  in the valley. The Snaggle is at a bed 0.4 % of the time.

## Not done

- Things that lie in a bed, such as a fruit or a toy, are still drawn at the height of the floor, so a small one is hidden
  inside. There are 0.00 to 0.06 of them at a time. GSERVER has the things in the valley, so this is left to it.
- The feet do not reach up for the step. The body rises within about 25 cm of walking, and for a moment the front foot is
  inside the edge.
- The bed is still a plain disc. How it looks belongs to GSERVER.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0186.txt`.

## Tested

- All 280 tests: 0 failed. They do not cover this change, which is drawing only.
- The 16 behaviour checks were not run, because the simulation is the same as in 0185.
- Filmed with the world paused and the creatures moved by the script: a grown wembit, a child and the Snaggle across a bed,
  one asleep in the middle, one asleep at the edge, and a crossing from the follow camera.
- Not filmed: a real crossing in live play, the bed in the tree house, two sleepers in one bed, and the moment in which one
  at the edge gets into the bed. Judged from still pictures by the one who made it.

## Questions

- None for this job.
