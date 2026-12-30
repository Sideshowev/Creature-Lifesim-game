# 0182: Children keep old wembits company

Status: ready
Branch: job/0182-old-company
Depends on: 0181
Unreal version: 5.9

## Goal

Old wembits and children have nothing to do with each other. A child visits an old one now and then.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h/.cpp`
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.cpp`

## What to build

1. `FindCompany`: for 40 seconds in every 150, a child that wants nothing else visits the nearest old one within 15 m that
   is at ease too. The old one waits for it. No new random draw and nothing new to save.
2. On screen the two look at each other with a happy face, and sit down as they do anyway when they stand about.

## Done when

- Over 12 worlds they are together more, and meals, births, tag and length of life stay about the same.
- A real visit has been filmed.
- All tests and the 16 behaviour checks pass and a clean rebuild has no errors.
