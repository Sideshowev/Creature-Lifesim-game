# 0191: Picking up and putting down by hand

Status: ready
Branch: job/0191-pick-up
Depends on: 0190
Unreal version: 5.9

## Goal

A wembit takes a thing from the ground with both hands and sets it down with both hands. Until now the thing flew to it, and
fell from it.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.h/.cpp`, `SimWembitAnim.h/.cpp`
- `SimValleyActor.h/.cpp`, `SimGrowthActor.cpp`, `SimEggActor.cpp`, `SimShownThing.h` in the same folder

## What to build

1. Taking up: it steps up, bends down, lays both palms on the thing where it lies, and lifts it to its belly or its mouth.
   For a low thing it bends deeper.
2. Putting down: the same the other way. It lets go once the thing is on the ground, and then stands up.
3. It stays turned to the thing until then. If somebody else moves or takes the thing, it lets go at once.
4. Drawing only. In the world a thing is taken and put down in one step, as before.

## Done when

- The gap between palm and surface has been measured in every frame of a lift, a hold and a put-down.
- Staged and real moments have been filmed, all tests pass, and a clean rebuild has no errors.
