# Brief 0152: one that has arrived does not count as walking

- **Status:** open
- **Branch:** `job/0152-hungry-mothers`
- **Depends on:** brief 0151
- **Unreal version:** 5.9

## Goal

Find out whether a mother that waits for her baby starves more in a hungry valley (report
0147 left it open), and mend it if so.

## Files

- `CreaturesLifeSimGame/Source/SimCore/Private/SimWorld.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`: one new test.
- `build-logs/0152.txt` and `-report.md`.

## What to build

- `WalkStraight`: one that is a rounding error short of where it stops has arrived. It
  counted as walking for as long as it stood there, and walking costs energy.

## Done when

- A measurement answers the question, and the tests and behaviour checks pass.
