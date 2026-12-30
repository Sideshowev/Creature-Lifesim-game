# Brief 0144: wembits play tag

- **Status:** open
- **Branch:** `job/0144-playing-together`
- **Depends on:** brief 0143
- **Unreal version:** 5.9

## Goal

Wembits played with toys, but never with each other.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h/.cpp`, `SimSaveFields.h`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`: one test.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`,
  `SimWembitAnim.h/.cpp`.
- `build-logs/0144.txt` and `-report.md`.

## What to build

- Two within 3 m that are a little bored and have nothing better to do now and then play
  tag for up to 20 seconds. The young play more than the grown. The old do not play.
- They face each other and hop. Then one runs in a bend and looks back now and then, and
  the other chases. Whoever is caught hops, and becomes the one that chases.
- Hunger, tiredness, pain, fear, a death close by, sleep, a touch or a word from the
  caretaker ends the game.
- Playing makes them less bored.
- Seven new saved fields at the end of `FWorldCreature`. An older save loads without them.

## Done when

- Rows of frames show the hops and the chase, and the tests and behaviour checks pass.
