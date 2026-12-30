# 0164: the Snaggle takes eggs

Status: done
Branch: job/0164-snaggle-takes-eggs
Depends on: 0163
Unreal version: 5.9

## Goal

The Snaggle can carry off an egg that nobody guards. The egg always stays whole. The caretaker can fetch it back.

## Files

- `Source/SimCore`: `SimSnaggle.cpp`, `SimWorld.cpp`, `SimWorld.h`, `SimSaveFields.h`, `SimInspect.cpp`, `SimPlay.cpp`
- `Source/SimCoreTests/SimSnaggleTests.cpp`
- `Source/CreaturesLifeSimGame`: `SimShownThing.h` (new), `SimEggActor`, `SimGrowthActor`, `SimSnaggleActor`, `SimValleyActor.cpp`, `SimGameMode.cpp`, `SimHud.cpp`, `SimDeveloperPages.cpp`

## What to build

- An egg it sees, in a place it may enter, that nobody guards: it walks up, takes it in its mouth and carries it to its den.
- It never eats or breaks an egg.
- Wembits scold it for an egg as they do for food.
- The hand can take the egg from its mouth or from the den.
- A notice to the player, and N goes to the egg.
- Eggs are drawn at its mouth, and are taken and laid down with care.

## Done when

- Tests cover a free egg, a guarded one, a lit cottage, the hand, a scolding mother, and a save in the middle.
- All tests and behaviour checks pass, a clean rebuild passes, and a theft is seen in the game.
