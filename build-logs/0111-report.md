# Brief 0111 Report

Written by the reviewer (Claude), who also wrote the brief and ran everything below.

## Done

- `SimSettingsPage.h`: by the reviewer.
- `SimSettingsPage.cpp`: the lines of the page, and the limit's steps. By the local model from the reviewer's work sheet. It built the first time. The reviewer turned its spaces into tabs and made one line clearer.
- `SimPlayerController.h`, `SimPlayerController.cpp`, `SimHud.cpp`: the O key, Left and Right, the page, and O in the line of keys. By the reviewer, as each is a few lines in a long file.

No module, asset or setting of the project was changed.

## Not done

- Nothing in the brief was skipped. Keys cannot be changed, as the brief says.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0111.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.**

- `run-tests.ps1`: 221 run, 0 failed.
- **Scripted run.** The script is not in this commit.

| Action | Result |
|---|---|
| Right with no page open | The limit did not change |
| O, then Left at no limit | The page opened, and it stayed at no limit |
| Right twice | 10, then 20 |
| Down, then Right and Left | The limit stayed at 20 |
| Right 30 times, then Left 30 times | Stopped at 200, then at no limit |
| Limit 1, set by the script, and two eggs due three seconds later | One hatched, the other was due and waited |
| Left, to no limit | The waiting egg hatched within three seconds |
| O again | The page closed |

- **Not seen:** the limit kept through a save and opened again (`MaxCreatures` is in the list of saved fields), and changing it while paused.

## For you to try

- Is O a good key, and are steps of 10 up to 200 right?
- Does the list of controls say everything a new player needs?

## Questions

None.
