# Brief 0108 Report

Written by the reviewer (Claude), who also wrote the brief and ran everything below.

## Done

- `SimPlayerController.h`, `SimHud.h`: by the reviewer.
- `SimValleyActor.cpp`: the tools and the case in new worlds, and their looks. By the local model from the reviewer's work sheet, which gave most of the code. It put a stray full stop before several lines and did not get the file to build in three rounds. The reviewer took the full stops out.
- `SimPlayerController.cpp`: the K and B keys, and which tool was just found. By the local model in the same way.
- `SimHud.cpp`: the kit, the line for a found tool, and the bars. By the local model in the same way. It dropped `R: records` from the line of keys, and the reviewer put it back. The reviewer also made the card say `Mating urge` in place of the code name `UrgeToMate`.

No module, asset or setting was changed.

## Not done

- Nothing in the brief was skipped.
- The beacon has no sound yet: the game has no sound at all.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0108.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.**

- `run-tests.ps1`: 221 run, 0 failed.
- **Scripted run.** The script pressed the keys and aimed the hand straight at each tool. It is not in this commit.

| Action | Result |
|---|---|
| K with no tools | The kit said there is nothing yet |
| Take the health scanner | In the kit, and `You found the health scanner` showed |
| B before the beacon was found | No sound was made |
| Take the drive scanner, then the beacon | Both in the kit |
| B while paused | No sound was made |
| B after that | One beacon sound in the world |
| 6.6 seconds after the last find | The game no longer counted a tool as just found |
| Choose a wembit, then K | The card showed bars for health and the six drives, and the kit listed the three tools |

- **Not run in the game:** `Mating urge` was only built.
- **Not seen:** the word `beacon` at the hand, how many wembits heard it (none had hatched), the other four tools, the case being opened, and a saved world with tools being opened again.

## For you to try

- Are the tools easy to notice and to point at? They are flat, blue-green discs.
- Are K and B good keys?

## Questions

None.