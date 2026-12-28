# Brief 0114 Report

Written by the reviewer (Claude), who also wrote the brief and ran everything below.

## Done

- `SimFamilyPage.h`: by the reviewer.
- `SimFamilyPage.cpp`: the lines of the page, read from the life records. By the local model from the reviewer's work sheet. It built the first time and was not changed.
- `SimPlayerController.h`, `SimPlayerController.cpp`, `SimHud.cpp`: the G key, the page, and the key in the kit. By the reviewer, as each is a few lines in a long file.

No module, asset or setting was changed.

## Not done

- Nothing in the brief was skipped.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0114.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.**

- `run-tests.ps1`: 221 run, 0 failed.
- **Scripted run.** The script laid eggs with chosen parents, named most of the young and ended one life. It is not in this commit.

| Action | Result |
|---|---|
| G before the tool was found | No page opened |
| G with nobody chosen | The page opened. What it says was not looked at in this run. It is the same page as for T in job 0109 |
| A wembit from the first eggs | It said so, and listed three children and two grandchildren |
| One with both parents known | Its dead mother, its living father, its children and a grandchild |
| One with all its grandparents | Both parents, and the parents of each |
| Tab with the page open | It moved to the next wembit |
| G again | The page closed |

- **Not seen:** a family too long for the page, and a relative whose body is gone.

## For you to try

- Is G a good key?
- Would you like to jump from the page to a relative?

## Questions

1. Seen in passing: a new world starts at sunrise, and that looks darker than midnight does by the lamps. The Cradle's lamps are already out, as the simulation counts the sky as brighter. Should a new world start a little later in the morning?
