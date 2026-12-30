# Brief 0160: stolen food stays in its mouth

- **Status:** open
- **Branch:** `job/0160-food-in-its-mouth`
- **Depends on:** brief 0159
- **Unreal version:** 5.9

## Goal

Find out why the Snaggle seemed to raid less since job 0151, and look at a raid on film.
The film showed stolen food in the air beside the Snaggle while its model turned round.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimValleyActor.h` and `.cpp`.
- `SimSnaggleActor.cpp`, `SimGrowthActor.cpp` and `SimGameMode.cpp` in the same folder.
- `build-logs/0160.txt` and `-report.md`.

## What to build

- What a Snaggle carries off is drawn at the mouth of its model, the way the model faces.

## Done when

- The pictures show the food at its mouth all through a turn, and the build and the tests pass.
