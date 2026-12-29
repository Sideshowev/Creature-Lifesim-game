# Brief 0116 Report

Written by the reviewer (Claude), who also wrote the brief and ran everything below.

## Done

- `SimDeveloperPages.h`: by the reviewer.
- `SimDeveloperPages.cpp`: the text of the area view and the event log. By the local model from the reviewer's work sheet, which gave the helper functions and every phrase. It built the first time and was not changed.
- `SimSettingsPage.h` and `.cpp`: a line for developer mode, with its keys while it is on. By the reviewer.
- `SimPlayerController.h` and `.cpp`: the mode, off at each start, and the keys V and H. By the reviewer.
- `SimHud.cpp`: draws the two pages. By the reviewer.

**Changed after the first run:** the new line came between the creature limit and its explanation, and pushed the last line of keys off the page. The explanation now stands on the limit's own line.

No module, asset or setting was changed, and nothing in the simulation or the save.

## Not done

- Nothing in the brief was skipped. The event log page shows the newest 200 events. The world keeps 2,000.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0116.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.** The keys were pressed by a test script in the running game. It is not in this commit.

- `run-tests.ps1`: 221 run, 0 failed.
- **Pictures:** `build-logs/0116.png`: the settings, the areas and the event log.

| Check | Result |
|---|---|
| At the start | The mode was off, and V and H opened nothing |
| Right, then Left, on its line | On, then off. The creature limit was not touched |
| V and H while on | Each opened its page. H closed the event log |
| V and H after turning it off | Opened nothing |
| The tools in the kit | The same number before and after |
| Time to write the event log | 0.01 ms for the 17 events of that world |

- **Seen in the log:** hatchings, babble, typed words, a scratch and a slap.
- **Not seen:** the lines for a death, trouble, recovery, an egg, a mating, a learned word, a tool, the beacon and a gate, a shut hall in the area view, and the log with 200 events in it.

## For you to try

- Are V and H good keys?

## Questions

None.
