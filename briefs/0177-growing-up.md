# 0177: Children look for each other

Status: ready
Branch: job/0177-growing-up
Depends on: 0176
Unreal version: 5.9

## Goal

The first wembits of a new game keep together as babies (0176). As children they lost each other: alone for almost
half of the time, from about hour 5 to hour 17. They should meet, play and part again.

## Files

- `CreaturesLifeSimGame/Source/SimCore/Public/SimWorld.h`, `Private/SimWorld.cpp`
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`

## What to build

1. A child that wanders picks, for half of its walks, the nearest other young one that is awake and can be reached.
   With nobody to go to, nothing changes for it.
2. Nothing new is saved with the world.
3. A test for it. The test for tag on a narrow ramp runs in five worlds instead of one.

## Done when

- Hours 0 to 30 of new games have been measured before and after: company, play, meals, deaths, the next generation.
- The group has been filmed out of doors by day.
- All tests and behaviour checks pass and a clean rebuild has no errors.
