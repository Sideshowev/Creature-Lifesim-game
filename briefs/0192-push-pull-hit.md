# 0192: Pushing, pulling and hitting by hand

Status: ready
Branch: job/0192-push
Depends on: 0191
Unreal version: 5.9

## Goal

A wembit that pushes, pulls or hits something has its palms on it. Until now it waved its arms in the air, up to half a metre
or more away from the thing.

## Files

- `CreaturesLifeSimGame/Source/SimCore/Private/SimWorld.cpp`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.h/.cpp`, `SimWembitAnim.h/.cpp`
- `SimValleyActor.h/.cpp`, `SimGrowthActor.cpp`, `SimEggActor.cpp` in the same folder

## What to build

1. In the world: before a wembit pushes, pulls or hits a toy, a machine, a lever or another wembit, it goes right up to it, as it
   already does before it eats or picks up. Not for a gate, where it would stand in the way, and not for food, plants, beds and
   hazards.
2. On screen: it steps up what is left, and lays both palms on the near side. It strikes with its right hand.
3. A loose thing leaves with the hands: a push sends it off, a pull draws it in, and it rolls over the ground.
4. A flat side, a round thing, another wembit that stands and one that lies each have their own shape for the hands.
5. The bones are worked out in every frame while the hands are on something.

## Done when

- The gap between palm and surface has been measured in real moments of a game, before and after.
- Learning, births and sleep are as before.
- All tests and behaviour checks pass, and a clean rebuild has no errors.
