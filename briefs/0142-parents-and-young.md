# Brief 0142: parents and young keep together

- **Status:** open
- **Branch:** `job/0142-parents-and-young`
- **Depends on:** brief 0141
- **Unreal version:** 5.9

## Goal

A hatchling and its parents took no more notice of each other than strangers do, and
nobody ever came back to look at an egg.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h/.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`: one test.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`.
- `build-logs/0142.txt` and `-report.md`.

## What to build

- A baby follows its mother, or its father if she is dead, when it is doing nothing that
  needs it elsewhere. It explores no further than 4 m from her.
- A new hatchling first sits in its shell for 6 seconds.
- A wandering parent often goes to its nearest egg and stays there for a few seconds.
- On screen a baby beside its mother looks up at her, and a parent looks at its egg.
- Nothing new is saved with the world.

## Done when

- Rows of frames show each of them, and the tests and behaviour checks pass.
