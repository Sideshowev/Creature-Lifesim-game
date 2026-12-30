# Brief 0139: courtship and laying an egg can be seen

- **Status:** open
- **Branch:** `job/0139-courtship`
- **Depends on:** brief 0138
- **Unreal version:** 5.9

## Goal

A pair mated standing apart with nothing to see, and an egg as large as its mother
appeared under her while she walked on.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`,
  `SimWembitAnim.h/.cpp`, `SimEggActor.cpp`.
- `CreaturesLifeSimGame/Source/SimCore/`: `SimCreature.h/.cpp`, `SimWorld.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`: one test.
- `build-logs/0139.txt` and `-report.md`.

## What to build

- Two that court step up to each other, hold out their hands and sway.
- A mother grows round while she carries her egg.
- In the simulation she keeps still for 5 seconds before she lays and 5 after, unless she
  is afraid. On screen she sits down, lays, steps off the egg and turns round to look at it.
- An egg is half its size when it is laid and grows until it hatches. Only for show.
- Nothing new is saved with the world.

## Done when

- Rows of frames show each of them, and the tests and behaviour checks pass.
