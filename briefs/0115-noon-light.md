# Brief 0115: noon light

- **Status:** open
- **Branch:** `job/0115-noon-light`
- **Depends on:** brief 0114
- **Unreal version:** 5.9

## Goal

At noon the valley is so bright that pale things lose their colour: cream fur
turns plain white and the grass goes chalky. Day should look bright, with its
colours kept. Night should stay as it is.

## Files

`CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimSkyActor.cpp`. Also
`build-logs/0115.txt`, `build-logs/0115.png` and `build-logs/0115-report.md`.

## What to build

1. The camera aims a little darker as daylight comes up, and returns to today's
   aim as it goes. The world's own daylight decides, so it changes smoothly.
2. At midnight the picture is the same as before.

## Do not

- No change to the sun, the moon, the lamps or the simulation.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] Pictures at morning, noon, near dusk and midnight. At noon an egg shows its
      shading, and midnight looks as it did.

## Notes for the reviewer

- The brightest exposure limit is not the cause: 3, 4 and 5 look the same.
