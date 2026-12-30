# 0167: indoor play

Status: done
Branch: job/0167-indoor-play
Depends on: 0166
Unreal version: 5.9

## Goal

Tag and toys look right close up in a cottage and in the tree house.

## Files

- `Source/CreaturesLifeSimGame`: `SimShownThing.h`, `SimGrowthActor.cpp`
- `Source/SimCore/Private/SimWorld.cpp`
- `Source/SimCoreTests/SimWorldTests.cpp`

## What to build

- A ball that is pushed or hit rolls to its new place. It does not jump.
- It goes away from the body that pushes it. One that a wall stops rolls off sideways.
- The thought of sleep does not end a game of tag for one that is not tired.

## Done when

- Tag and toys are seen in both places. Tests, behaviour checks and a clean rebuild pass.
