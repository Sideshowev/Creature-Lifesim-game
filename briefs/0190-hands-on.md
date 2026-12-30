# 0190: Hands on what they hold

Status: ready
Branch: job/0190-hands
Depends on: 0189
Unreal version: 5.9

## Goal

A wembit holds a thing with its hands. Until now the thing was placed from the chest bone, the arms went to fixed angles,
and the hands hung in the air beside it.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitAnim.h/.cpp`, `SimWembitActor.h/.cpp`
- `SimValleyActor.h/.cpp`, `SimGrowthActor.h/.cpp`, `SimEggActor.h/.cpp`, `SimGameMode.cpp` in the same folder

## What to build

1. For what it carries, and for what it eats from its hands: find where each palm meets the surface of the thing, bring the
   arm there with two bones, and turn the palm to the surface and the fingers round it.
2. The thing goes where the hands are, in the same frame. Fruit, bun, ball and egg, each at the size it is drawn.
3. The arms are short. The shoulder may come along, the arm may grow a little longer, and a small thing sinks into the fur.

## Done when

- The gap between each palm and the surface has been measured in every frame of a hold, before and after. Above half a
  centimetre is a failure.
- It has been filmed close up, all tests pass, and a clean rebuild has no errors.
