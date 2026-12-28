# Brief 0113 Report

Written by the reviewer (Claude), who also wrote the brief and ran everything below.

## Done

- `SimLampActor.h`: by the reviewer. It first included the wrong header for `FVec2`, which cost three failed builds.
- `SimLampActor.cpp`: two lamps for each area with light of its own. By the local model from the reviewer's work sheet, which gave most of the code. After the first run the reviewer changed how strong a lamp is (see below) and made the light a third weaker.
- `SimGameMode.cpp`: starts the lamps with the valley and the sky. By the reviewer.

**Changed after the first run:** the Cradle's lamps still glowed at noon. A lamp's strength is now what it gives over the sky's light in its area, the rule the simulation has. The brief was changed to say so.

No module, asset or setting was changed. The ball uses the engine's own `EmissiveMeshMaterial`.

## Not done

- Nothing in the brief was skipped.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0113.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.**

- `run-tests.ps1`: 221 run, 0 failed.
- **Pictures:** `build-logs/0113.png`. From the top left: noon, dusk, midnight, close to a lamp at midnight, and the Terraces at midnight. A test script stepped the world on to each hour. It is not in this commit.

| Check | Result |
|---|---|
| Noon | The Cradle's lamps were out. Those of the Works were lit |
| Dusk and midnight | All four were lit, and wembits and eggs could be made out |
| The Terraces at midnight | Dark, but for the edge near the Cradle |
| Time for a frame, when each picture was asked for | 3.5 to 5.2 ms, at 1280 by 720 |

- **Not seen:** the lamps coming up slowly over a real dusk, a hall with a lamp of its own, and the lamps after another world is opened.

## For you to try

- Is warm light right for the Sennow, or should it be blue-green like their tools?
- Is the night now too bright near the Cradle?

## Questions

None.
