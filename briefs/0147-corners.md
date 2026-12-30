# Brief 0147: the untested corners of 0141 to 0146

- **Status:** open
- **Branch:** `job/0147-corners`
- **Depends on:** brief 0146
- **Unreal version:** 5.9

## Goal

The last six jobs each listed things that were not tested. Test them, and fix what fails.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h/.cpp`, `SimSnaggle.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/`: `SimBreedingTests.cpp`, `SimSnaggleTests.cpp`.
- `build-logs/0147.txt` and `-report.md`.

## What to build

- The Snaggle goes round a wembit that sleeps or lies dead.
- A parent and its baby hold each other across an opening between two places too.
- Tests for: play in a small room; saving during a game, a raid and a scolding; a baby whose
  parent is up the ramp, with its mother and as an orphan; two upset babies; a shove at the
  edge of the deck.
- Measure what waiting and play do when food is short, and load a save from before 0141.

## Done when

- The tests and behaviour checks pass, and the new tests of the two fixes fail without them.
