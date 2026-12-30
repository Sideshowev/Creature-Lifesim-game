# 0165: eating from its paws

Status: done
Branch: job/0165-eating-up-close
Depends on: 0164
Unreal version: 5.9

## Goal

A meal looks right up close. A wembit chewed with empty paws raised while its fruit lay on the ground. And the egg moments that 0164 left unfilmed are looked at.

## Files

`Source/CreaturesLifeSimGame`: `SimWembitActor`, `SimWembitAnim`, `SimValleyActor`, `SimGrowthActor.cpp`, `SimGameMode.cpp`, `SimHud.cpp`

## What to build

- After the first bite it takes the food up, holds it before its mouth and nibbles. The food comes closer as it gets smaller. When it stops, the food falls back to its place.
- A baby is too small to hold food, and goes on eating from the ground.
- If two eat the same thing, only the first holds it.
- Only for show: the simulation does not change.

## Done when

- A grown one, a child and a baby are seen at a meal. Scolding over an egg, a hatching in the den, an egg picked up and the notice are seen.
- All tests and a clean rebuild pass.
