# 0181: Old wembits know where food lies

Status: ready
Branch: job/0181-old-and-hungry
Depends on: 0180
Unreal version: 5.9

## Goal

Old wembits are hungry half of the time, and about three in ten of the first wembits starve in old age. Find the cause,
and give old age some rest without making it quicker or longer.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h/.cpp`
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`

## What to build

1. `FindKnownFood`: the nearest food or fruit within 35 m that lies free and can be reached, for an old one that is hungry.
2. An old one that is hungry and picks a place to wander to picks that one. No new random draw and nothing new to save.
3. Genes and walking speed stay as they are.

## Done when

- The cause has been measured, one thing at a time.
- Over 12 worlds hunger in old age falls, and births and length of life stay about the same.
- All tests and the 16 behaviour checks pass and a clean rebuild has no errors.
