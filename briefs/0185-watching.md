# 0185: Wembits watch the Snaggle's ball game

Status: ready
Branch: job/0185-watching
Depends on: 0184
Unreal version: 5.9

## Goal

When the Snaggle plays with a ball, the wembits near it take notice: curious, from where it is safe.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `Public/SimWorld.h`, `Private/SimWorld.cpp`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`
- `CreaturesLifeSimGame/Source/SimCoreTests/SimSnaggleTests.cpp`

## What to build

1. `FindGameToWatch`: the Snaggle whose game a wembit can see, 2.5 to 8 m away, with no wall between them.
2. On screen a wembit that stands and is at ease turns to it and looks curious, for 5 seconds, the young for 9. Then it has
   seen enough for 14 seconds. One that walks only turns its head.
3. Nothing changes in what the wembits or the Snaggle do.

## Done when

- A test shows who can watch and when.
- Real games have been filmed.
- All tests and behaviour checks pass and a clean rebuild has no errors.
