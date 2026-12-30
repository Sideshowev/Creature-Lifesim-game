# Brief 0162: picking up and putting down

- **Status:** open
- **Branch:** `job/0162-pick-up-and-put-down`
- **Depends on:** brief 0161
- **Unreal version:** 5.9

## Goal

A thing that a wembit picked up jumped from the floor to over its head in one frame, from as far
as 0.8 m away. One that it put down appeared in the middle of its body. Both should look like
something it does with its hands.

## Files

- `CreaturesLifeSimGame/Source/SimCore/Public/SimWorld.h`, `Private/SimWorld.cpp` and
  `Private/SimSaveFields.h`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimWorldTests.cpp`.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimGrowthActor.h` and `.cpp`.
- `build-logs/0162.txt` and `-report.md`.

## What to build

- A wembit goes right up to a loose thing before it eats it or picks it up. If something is in the
  way, it does it from where it is, as before.
- It puts a thing down before its feet.
- The thing goes up before the body and in over the head, and comes down the same way.
- A test for the first two.

## Done when

- The pictures show it, and the build, the tests and the 16 behaviour checks pass.
