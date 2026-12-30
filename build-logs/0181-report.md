# Report 0181: old wembits know where food lies

## Done

- `SimWorld.h/.cpp`: `FindKnownFood`, used in `Wander`.
- `SimBreedingTests.cpp`: test `Breeding_AHungryOldOneKnowsWhereFoodLies`.

## The cause

12 new games of 85 hours, day and night. The trials with one gene changed ran in 6 games each. "Hungry" is a hunger above 0.4.

| | Old ones hungry | Their energy | Births | Mean life of the first six, hours |
|---|---|---|---|---|
| Before | 51 % | 0.60 | 213 | 78.1 |
| Trial: old ones walk as fast as grown ones (6 games) | 32 % | 0.73 | 104 | 79.5 |
| Trial: old ones tire like grown ones (6 games) | 47 % | 0.63 | 103 | 77.9 |
| Trial: old ones walk at 0.85 in place of 0.7 | 41 % | 0.67 | 212 | 78.8 |
| **Now: they know where food lies** | **24 %** | **0.78** | **208** | **79.1** |

- Grown ones in the same hours are hungry 22 to 24 % of the time, so it was not a crowded valley.
- The slow walk is the main cause. An old one looks for food by walking to places at random, and at its pace that takes too long.
- Deaths by starving in old age, among all wembits in those games: 21 before, 0 now. With a walk of 0.85 it was 13.
- One or two grown ones starve in 12 games, before (1) and now (2).

## Not done

- Children do not yet keep old ones company. That is the next idea.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0181.txt`.

## Tested

- All 277 tests: 0 failed. One of them is new.
- The 16 behaviour checks: 0 failed.
- Not filmed, as nothing new is drawn. Not tried with a world saved before this change; nothing new is saved.

## Questions

- 35 m and "an old one knows" are my choice. It knows of food that has just fallen, too, which is more than experience
  could tell it.
- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
