# Brief 0161: carried things turn with the wembit

- **Status:** open
- **Branch:** `job/0161-carried-things-turn`
- **Depends on:** brief 0160
- **Unreal version:** 5.9

## Goal

A toy or fruit over a wembit's head always faced the same way, so it seemed to spin in the
hands when the wembit turned. It should turn with the one that carries it. Also film moments of
ordinary play that were never seen: meetings in a doorway and on the ramp, a walk round a plant,
play indoors, and a Snaggle that is scolded until it drops its food.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimValleyActor.h` and `.cpp`.
- `SimWembitActor.cpp` and `SimGrowthActor.cpp` in the same folder.
- `build-logs/0161.txt` and `-report.md`.

## What to build

- A carried thing turns as much as the model of its carrier does, and stays so when put down.

## Done when

- The pictures show it, and the build and the tests pass.
