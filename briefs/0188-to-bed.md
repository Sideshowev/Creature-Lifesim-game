# 0188: To bed

Status: ready
Branch: job/0188-second-look
Depends on: 0187
Unreal version: 5.9

## Goal

A tired wembit goes to a bed to sleep. Until now it lay down wherever it stood, and the beds stood empty.

## Files

- `CreaturesLifeSimGame/Source/SimCore/Public/SimWorld.h`, `Private/SimWorld.cpp`, `Private/SimCreature.cpp`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.h/.cpp`
- `CreaturesLifeSimGame/Source/SimCoreTests/SimSnaggleTests.cpp`

## What to build

1. One that is tired and wants to sleep or rest walks to the nearest bed with room: within 6 m by day, 14 m at night. A bed
   has room for three. Without a bed it lies down beside another sleeper at night, or else where it is.
2. A baby stays with its parent, and a parent with its egg. Hunger, fear, pain and play come first.
3. The step aside of job 0187 keeps 25 cm from the edge of an area, where walls, doorways and drops are.

## Done when

- The share of sleep in a bed has been measured before and after.
- It has been filmed, all tests and behaviour checks pass, and a clean rebuild has no errors.
