# Brief 0149: getting up after a sleep

- **Status:** open
- **Branch:** `job/0149-getting-up`
- **Depends on:** brief 0148
- **Unreal version:** 5.9

## Goal

A wembit that walked off as it woke slid over the ground while it was still getting up, and
its stretch was cut off.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h/.cpp`, `SimSaveFields.h`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`: one test.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.cpp`.
- `build-logs/0149.txt` and `-report.md`.

## What to build

- One that wakes does not walk for 2.6 seconds: the time that getting up and the stretch
  take on screen. When it is afraid it is 0.4 seconds, and on screen it jumps up.
- It is not pushed aside in that time.
- The world saves until when (`UpAtStep`).

## Done when

- A row of frames shows it get up and stretch, and the tests and behaviour checks pass.
