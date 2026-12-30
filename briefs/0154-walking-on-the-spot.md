# Brief 0154: no walking on the spot

- **Status:** open
- **Branch:** `job/0154-walking-on-the-spot`
- **Depends on:** brief 0153
- **Unreal version:** 5.9

## Goal

After brief 0152 a few wembits, mostly babies, still walk on the spot. Find out why, and
put right what is a fault.

## Files

- `CreaturesLifeSimGame/Source/SimCore/Public/SimWorld.h` and `Private/SimWorld.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`.
- `build-logs/0154.txt` and `-report.md`.

## What to build

- One that runs from another keeps to that one, unless a different one is much nearer.
- One that wanders and is wedged between a thing and somebody else wanders elsewhere.
- A parent that waits for its baby, and a baby that was soothed, do not change their minds
  at every step.
- A test: nobody turns round at every step for two seconds.

## Done when

- Walking on the spot is clearly rarer over many valleys, no more wembits starve than
  before, the build passes and the tests pass.
