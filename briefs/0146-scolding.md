# Brief 0146: wembits scold the thief

- **Status:** open
- **Branch:** `job/0146-scolding`
- **Depends on:** briefs 0143 and 0145
- **Unreal version:** 5.9

## Goal

The Snaggle took food from under their noses and the wembits did not care. It also walked
straight through any wembit that stood in its way.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h/.cpp`, `SimSnaggle.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimSnaggleTests.cpp`: two tests.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`,
  `SimWembitAnim.h/.cpp`, `SimSnaggleActor.cpp`, `SimSnaggleAnim.h/.cpp`.
- `build-logs/0146.txt` and `-report.md`.

## What to build

- A grown wembit within 6 m of a Snaggle that carries off food goes after it to 2.4 m and
  scolds it. Not when it is afraid, hurt, weak, asleep, laying or called.
- Each one that scolds frightens the Snaggle a little. Two or more make it drop the food
  and leave. One alone does not.
- The Snaggle shoulders aside those in its way. It hurts nobody by that.
- On screen a scolding wembit looks cross and shakes a fist. The Snaggle runs in low with
  its ears back, and holds its head up a little with what it took.
- Nothing new is saved with the world.

## Done when

- Frames show the scolding and the shove, and the tests and behaviour checks pass.
