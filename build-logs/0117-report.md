# Brief 0117 Report

Written by the reviewer (Claude), who also wrote the brief and ran everything below.

## Done

- `SimGenePage.h` and `SimWorldGraphs.h`: by the reviewer.
- `SimGenePage.cpp` and `SimWorldGraphs.cpp`: the text of the genome view and the numbers of the graphs. By the local model from the reviewer's work sheets. Both built the first time. The reviewer added a pair of braces, renamed one helper so that it does not share a name with one in `SimHud.cpp`, and made the two changes below.
- `SimHud.h` and `.cpp`: draws the graphs, and the genome page. By the reviewer.
- `SimPlayerController.h` and `.cpp`, `SimSettingsPage.cpp`: the keys J and X. By the reviewer.

**Changed after the first run:** the work sheet asked for three decimals, which showed small genes such as 0.0002 as 0. Numbers now have three significant digits. The mating urge read "urgetomate".

No module, asset or setting was changed, and nothing in the simulation or the save.

## Not done

- Nothing in the brief was skipped.
- A parent's genes show only while its body is in the world, as the brief says.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0117.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.** The keys were pressed by a test script in the running game. It is not in this commit. It gave two hatchlings a child with mixed genes, and ran the world for six hours of play.

- `run-tests.ps1`: 221 run, 0 failed.
- **Pictures:** `build-logs/0117.png`: the first and the last genes of the child, and the graphs.

| Check | Result |
|---|---|
| J and X before the mode is on | Opened nothing |
| J in the first hour | Says that the first hour is not over |
| The child's genes | 117 lines for 117 genes, each beside both parents |
| Small numbers | No gene that is not 0 reads as 0 |
| The graphs after six hours | All seven match the world's own samples |
| Time to write the genome page | 0.16 ms. Measured before the numbers were changed |

- **Not seen:** a graph with an egg or a death in it, one near 240 hours, a wembit whose parents are gone, and a gene for one sex only.

## For you to try

- The genes have their names from the code, such as `HungerRisePerSecond`. Is that right for this mode?

## Questions

None.
