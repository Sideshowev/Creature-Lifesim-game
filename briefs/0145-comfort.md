# Brief 0145: a parent comforts its baby, and waits for it

- **Status:** open
- **Branch:** `job/0145-comfort`
- **Depends on:** brief 0144
- **Unreal version:** 5.9

## Goal

A baby followed its mother, but she took no notice of it. A frightened baby ran about alone.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h/.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`: one test.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`,
  `SimWembitAnim.h/.cpp`.
- `build-logs/0145.txt` and `-report.md`.

## What to build

- A baby with fear or pain of 0.3 or more goes to its mother if she is within 8 m, or to
  its father if she is dead, and the parent comes to it. They hold each other until it is calm.
- Held, its fear and pain fade faster.
- Not while a hazard is close, or when the parent is itself afraid, asleep, laying, very
  hungry or very tired, or when either was called by the caretaker.
- A wandering parent stops for a baby that lags 2.5 to 9 m behind, half of the time.
- On screen the two come together and hug.
- Nothing new is saved with the world.

## Done when

- A row of frames shows a hug, and the tests and behaviour checks pass.
