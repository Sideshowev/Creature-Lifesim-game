# 0176: The first wembits keep together

Status: ready
Branch: job/0176-first-hour
Depends on: 0175
Unreal version: 5.9

## Goal

A new game starts with eggs and no parents. The hatchlings had nobody to follow, drifted apart over the valley, and
were alone for half of the time. The first hours of a game should show a little group.

## Files

- `CreaturesLifeSimGame/Source/SimCore/Public/SimWorld.h`, `Private/SimWorld.cpp`
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`

## What to build

1. A baby without a living parent follows the next older baby without one, by the same rules as a baby with a mother
   follows her. The oldest leads. It ends when they are children.
2. A baby with a living parent does what it did before.
3. Nothing new is saved with the world.
4. A test.

## Done when

- The first hours of a new game have been measured before and after: company, play, meals, deaths.
- Babies have been filmed live, and so has the group in a new game.
- All tests and behaviour checks pass and a clean rebuild has no errors.
