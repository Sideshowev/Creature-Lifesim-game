# Brief 0140: the Snaggle notices a touch in its sleep, and dreams

- **Status:** open
- **Branch:** `job/0140-snaggle-asleep`
- **Depends on:** brief 0139
- **Unreal version:** 5.9

## Goal

A sleeping Snaggle showed nothing when the hand scratched it, whoever's hand it was.

## Files

- `CreaturesLifeSimGame/Source/SimCore/Private/SimSnaggle.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimSnaggleTests.cpp`: one test.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimSnaggleActor.cpp`,
  `SimSnaggleAnim.h/.cpp`.
- `build-logs/0140.txt` and `-report.md`.

## What to build

- A scratch from a hand it does not trust wakes it, and it warns that hand.
- From a hand it knows it opens its eyes a little, leans into it, and sleeps on.
- Now and then its ears and paws twitch in a dream. Only for show.
- Nothing new is saved with the world.

## Done when

- Rows of frames show each of them, and the tests and behaviour checks pass.
