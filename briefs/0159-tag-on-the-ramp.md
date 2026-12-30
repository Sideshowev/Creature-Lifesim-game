# Brief 0159: no tag on the ramp

- **Status:** open
- **Branch:** `job/0159-tag-on-the-ramp`
- **Depends on:** brief 0158 and `fix/sleep-and-punishment-check`
- **Unreal version:** 5.9

## Goal

The review of jobs 0127 to 0156 found that one that runs in a game of tag on the ramp can
turn to and fro for up to 1.4 seconds.

## Files

- `CreaturesLifeSimGame/Source/SimCore/Private/SimWorld.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`.
- `build-logs/0159.txt` and `-report.md`.

## What to build

- A game of tag does not begin in a place as narrow as the ramp.

## Done when

- A test shows it, tag goes on elsewhere as often as before, and the build, the tests and
  the behaviour checks pass.
