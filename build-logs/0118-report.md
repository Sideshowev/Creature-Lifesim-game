# Brief 0118 Report

Written by the reviewer (Claude), who also wrote the brief and ran everything below.

## Done

- `SimViews.h`: by the reviewer.
- `SimViews.cpp`: each reading, either the caretaker's or the full one. By the local model from the reviewer's work sheet. It built the first time and was not changed.
- `SimScanMemory.h` and `.cpp`, `SimPlayerController.cpp`, `SimHud.h` and `.cpp`: use those readings in place of the caretaker's. By the reviewer.
- `SimSettingsPage.cpp`: names the four keys on the line for developer mode. By the reviewer.

No module, asset or setting was changed, and nothing in the simulation or the save.

## Not done

- Nothing in the brief was skipped.
- Turning the mode off also clears what a real chem or brain scanner had read. It fills again as the world goes on.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0118.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.** The keys were pressed by a test script in the running game. It is not in this commit.

- `run-tests.ps1`: 221 run, 0 failed.
- **Pictures:** `build-logs/0118.png`: the word, chemical, brain and family pages in developer mode, with an empty kit.

| Check | Result |
|---|---|
| Mode off, kit empty | No page opened, the card had none of the four parts, nothing was read |
| Mode on | All four pages opened, the card had all four parts, and its numbers were the world's own |
| Mode off again | The same as at first, and what had been read was forgotten |
| The kit | Empty all the way through |
| Two real tools, mode off | One page and two parts of the card, as before this job |

- **Not seen:** the settings page with its longer line, and the word and family pages of a wembit that knows words or has a family.

## For you to try

- Is it right that the pages still have the tools' names in developer mode?

## Questions

None.
