# Brief 0141: wembits notice a death

- **Status:** open
- **Branch:** `job/0141-a-death-is-noticed`
- **Depends on:** brief 0140
- **Unreal version:** 5.9

## Goal

When a wembit died the others walked on as if nothing had happened. And a body up in a
tree house would have sunk through the floor and hung below it.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h/.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`: one test.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`,
  `SimWembitAnim.h/.cpp`.
- `build-logs/0141.txt` and `-report.md`.

## What to build

- One within 3.5 m of a death, with no wall between, stands still for its first 8 seconds,
  and its parents, young, brothers and sisters for 20. Not if it is afraid.
- On screen it turns to the body, looks sad and lets its ears hang. For 2 minutes its
  family looks sad again whenever it comes near.
- On a raised floor a body dwindles instead of sinking.
- Nothing new is saved with the world.

## Done when

- Rows of frames show each of them, and the tests and behaviour checks pass.
