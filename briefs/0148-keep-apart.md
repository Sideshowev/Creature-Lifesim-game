# Brief 0148: wembits keep apart

- **Status:** open
- **Branch:** `job/0148-keep-apart`
- **Depends on:** brief 0147
- **Unreal version:** 5.9

## Goal

Wembits stood and walked inside one another.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h/.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimBreedingTests.cpp`: one test, and a larger
  sample in another.
- `build-logs/0148.txt` and `-report.md`.

## What to build

- Two that are closer than 0.2 m times the sum of their sizes step apart, at up to 0.6 m/s.
  One that walks also goes past on its right.
- One that sleeps, lies dead or lays stays where it is. One that is busy stays if the other
  can go.
- A parent with nothing in hand looks in on its egg for 25 seconds out of every 90, if the
  egg is within 15 m and it is neither hungry nor afraid. (Added on the way: a larger
  sample showed that parents hardly visited their egg more than a stranger did.)
- Nothing new is saved with the world.

## Done when

- A measurement shows fewer overlaps and no harm to food or young, and the tests and
  behaviour checks pass.
