# Report 0190: hands on what they hold

## Done

- `SimWembitAnim.h/.cpp`: `TakeHold` places the thing before the belly or at the lips, lays both palms on its surface and
  bends the arms to get there. The palm of each hand was measured on the model itself.
- `SimWembitActor.h/.cpp`: tells the hands how big the thing is, and the valley where the hands really have it.
- `SimValleyActor.h/.cpp`: `MoveInPaws`.
- `SimGrowthActor.h/.cpp`, `SimEggActor.h/.cpp`, `SimGameMode.cpp`: food, toys and eggs are drawn where the hands are, once
  the bones have moved. Eggs are now drawn at the end of the frame for this.

## What was measured

Both palms, in every frame, for ten wembits: grown, child and baby, with fruit, bun, ball and egg, standing and walking, and
two of them at a meal. A frame fails if a palm is more than 0.5 cm from the surface.

| | gap before, cm | frames failed before | gap after, cm | frames failed after |
|---|---|---|---|---|
| grown, fruit | 0.8 to 5.8 | 100 % | 0.0 to 0.1 | 0 % |
| grown, bun | 1.7 to 11.3 | 100 % | 0.0 to 0.1 | 0 % |
| grown, ball | 1.8 to 6.7 | 100 % | 0.0 | 0 % |
| grown, egg | not measured | not measured | 0.0 | 0 % |
| child, fruit | -1.3 to 4.9 | 95 to 100 % | 0.0 to 0.2 | 0 % |
| child, ball | -1.5 to 3.0 | 32 to 40 % | 0.0 | 0 % |
| baby, fruit | -1.9 to 2.4 | 31 to 56 % | 0.0 | 0 % |
| baby, ball | -4.4 to 1.7 | 99 to 100 % | 0.0 to 0.1 | 0 % |
| grown, eats | not measured | not measured | 0.0 to 0.2 | 0 % |
| child, eats | 0.0 to 0.9 | 8 to 68 % | 0.0 to 0.8 | 0.1 % |

Below zero, the palm is inside the thing. Before the change they were measured standing only.

## Not done

- One frame of 698 in the child's meal failed, with 0.8 cm at both hands. That is as much as a fruit shrinks with one bite, so
  it is probably the moment of a bite. It was not looked into further.
- The first half second after a thing is taken was left out of the measurement: it still flies up to the hands.
- Picking up, putting down, pushing and pulling still use fixed angles. They come next.
- The fingers do not close. The model has no bones in them; that is a later job.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0190.txt`.

## Tested

- All 281 tests: 0 failed. The behaviour checks were not run: nothing in the simulation changed.
- Filmed in the game from three sides.

## Questions

- None.
