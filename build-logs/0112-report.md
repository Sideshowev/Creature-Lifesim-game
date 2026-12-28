# Brief 0112 Report

Written by the reviewer (Claude), who also wrote the brief and ran everything below.

## Done

- `SimFirstEggs.h`: by the reviewer.
- `SimFirstEggs.cpp`: the six choices and their lines. By the local model from the reviewer's work sheet. It built the first time and was not changed.
- `SimValleyActor.h`, `SimValleyActor.cpp`: a new world takes the chosen starters. By the reviewer.
- `SimPlayerController.h`, `SimPlayerController.cpp`, `SimHud.cpp`: the page and its keys. By the reviewer, as each is a few lines in a long file.

No module, asset or setting was changed.

## Not done

- Nothing in the brief was skipped.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0112.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.**

- `run-tests.ps1`: 221 run, 0 failed.
- **Scripted run.** The script is not in this commit. It read each egg's genome and compared it with the starters.

| Action | Result |
|---|---|
| F5, then 0 | The page opened with the six from before, and the world was paused |
| Change three eggs, then Escape | Back at the list, and the world in play had its own eggs |
| 0, then F5 | Everything closed, and time ran on from where it was |
| Change three eggs and wait | The world in play stood still |
| Enter | A new world at 0 seconds, with exactly the six chosen starters, females and males in turn |
| Two seconds later | Time was running |

- **Not seen:** a real save when the new world starts (the scripted run never saves), what happens when that save fails, and leaving a world where a wembit was chosen.

## For you to try

- Do the short descriptions make you want to choose?
- Is six the right number of eggs?

## Questions

1. The very first time the game is played there is no world, and it makes one with the six from before. Should a new player choose their eggs then too?
