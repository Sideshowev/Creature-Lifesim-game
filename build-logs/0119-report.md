# Brief 0119 Report

Written by the reviewer (Claude), who also wrote the brief, made the change and ran everything below.

## Done

- `SimValleyActor.cpp`: a new world gets five extra plants instead of nine, so fourteen in all. With them comes one extra bed instead of two, because the beds are laid out with the plants.

## Not done

- Nothing in the brief was skipped.
- Worlds already saved keep their 18 plants.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0119.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

- `run-tests.ps1`: 221 run, 0 failed.
- **In the game:** a new world has 14 plants and 4 beds. After 2.25 hours, 45 pieces of food lay about with 6 living. Picture: `build-logs/0119.png`.
- **The simulation alone,** 24 hours of play from hatchlings, nobody helping. The measuring program is not in this commit.

| Plants | Wembits | Worlds | Food lying about | Died | Lowest health |
|---|---|---|---|---|---|
| 18 (before) | 7 | 4 | 54 | 0 | 1.00 |
| 14 (now) | 7 | 6 | 39 | 0 | 0.95 |
| 12 | 7 | 4 | 32 | 0 | 1.00 |
| 18 (before) | 16 | 4 | 36 | 0 | 0.98 |
| 14 (now) | 16 | 6 | 14 | 0 | 0.89 |
| 12 | 16 | 4 | 3 | 1 | 0.00 |

- **Large families:** with 18 plants, 30 wembits were already short of food within 6 hours. With 14 that comes sooner. 30 wembits with 14 plants was not measured.
- **Not tested:** whether breeding slows in time as a world of 14 plants fills up.

## For you to try

- Does the valley still feel too full of food?

## Questions

None.
