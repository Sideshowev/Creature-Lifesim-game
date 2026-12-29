# Brief 0115 Report

Written by the reviewer (Claude), who also wrote the brief, made the change and ran everything below.

## Done

- `SimSkyActor.cpp`: the camera's aim for brightness goes from 1.0 at night, the engine's own value and what the game had all day, to 0.3 in full daylight. It follows the world's own daylight. By the reviewer: it is nine lines, too small for the local model.

No module, asset or setting was changed.

## Not done

- Nothing in the brief was skipped.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0115.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.**

- `run-tests.ps1`: 221 run, 0 failed.
- **Pictures:** `build-logs/0115.png`. From the top left: morning, noon, near dusk and midnight. A test script stepped the world on to each hour. It is not in this commit.
- Aims of 1.0, 0.0, -0.7 and -1.3 were compared at the same hours before 0.3 was chosen. At 1.0 pale things were plain white at noon. At 0.0 the night was too dark, which is why the night keeps its own aim. 0.3 was not compared side by side with its neighbours.

**Speed, measured on the way.** A game window of 1280 by 720 on a PC with an RTX 5090, before this change:

| In the world | Frames a second | Average frame |
|---|---|---|
| No wembits | 250 | 4.0 ms |
| 31 | 259 | 3.9 ms |
| 101 | 260 | 3.8 ms |
| 201 | 257 | 3.9 ms |

The world and the list of shapes to draw took 0.04 ms a frame on average with 31 wembits and 0.18 ms with 201. These were hatchlings of a few seconds old, drawn as plain shapes. A mid-range PC was not measured, and that is what the scope doc's aim of 30 is about.

- **Not seen:** the light changing over a real morning.

## For you to try

- Is noon now bright enough for you?

## Questions

None.
