# Brief 0143: the Snaggle raids food

- **Status:** open
- **Branch:** `job/0143-snaggle-raids`
- **Depends on:** brief 0142
- **Unreal version:** 5.9

## Goal

The Snaggle is the wembits' rival, but it only ever ate what lay about. It should now and
then take food from under their noses, and the player should be able to stop it.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h`, `SimSnaggle.cpp`,
  `SimSaveFields.h`, `SimInspect.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimSnaggleTests.cpp`: one test.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimSnaggleActor.cpp`,
  `SimValleyActor.h/.cpp`, `SimDeveloperPages.cpp`.
- `build-logs/0143.txt` and `-report.md`.

## What to build

- A hungry Snaggle whose nearest food has an awake wembit within 3 m runs in, takes it in
  its mouth and makes for its den. After 6 seconds it eats as soon as nobody is near.
- It hurts nobody in a raid. Those within 2.5 m get a fright.
- A slap or a crowd makes it drop the food. The hand can also take the food back.
- One that is the caretaker's friend (trust 0.7) does not raid.
- The food is seen in its mouth.
- Two new things it can be doing, and one new event. No new saved field.

## Done when

- A row of frames shows a raid, and the tests and behaviour checks pass.
