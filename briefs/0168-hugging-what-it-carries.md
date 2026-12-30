# 0168: hugging what it carries

Status: done
Branch: job/0168-everyday-moments
Depends on: 0167
Unreal version: 5.9

## Goal

Find the weakest-looking everyday moment of the wembits in ordinary play, and fix it.

What was seen: a carried thing sat on top of the head. The arms were up, but they are too short to reach it and were hidden behind the head.

## Files

- `Source/CreaturesLifeSimGame`: `SimWembitActor`, `SimWembitAnim`, `SimGrowthActor.cpp`, `SimEggActor.cpp`, `SimValleyActor.cpp`
- `Source/SimCore/Private/SimWorld.cpp`
- `Source/SimCoreTests/SimWorldTests.cpp`

## What to build

- A wembit hugs what it carries to its belly, with its arms round it, and leans back a little.
- It turns to a thing when it picks it up.

## Done when

- Carrying and picking up are seen in ordinary play. Tests, behaviour checks and a clean rebuild pass.
