# Brief 0110 Report

Written by the reviewer (Claude), who also wrote the brief, made the change and ran everything below. The local model was not used: the change is a few signs.

## Done

- `SimValleyActor.h`, `SimValleyActor.cpp`: north in the simulation is now Unreal's -Y, both ways, and `ToYaw` turns a facing into an Unreal yaw for bodies, noses and objects.
- `SimPlayerController.cpp`: the following camera uses `ToYaw`.
- `SimSkyActor.cpp`: the sun and moon stand over the same sides of the valley as before.
- `SimGameMode.cpp`: the camera starts south of the Cradle, looking north.

No module, asset, setting or saved world was changed.

## Not done

- Nothing in the brief was skipped.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0110.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.**

- `run-tests.ps1`: 221 run, 0 failed.
- **Scripted run.** The script is not in this commit.

| Check | Result |
|---|---|
| The Terraces from the starting camera | To the right of the Cradle |
| The Works from the starting camera | Beyond the Cradle |
| Four places turned into points on the screen and back | Each within 7 cm of where it was |
| Follow a wembit for 22 seconds while it turned four times | The camera looked along its facing, within 5 degrees each time it was read |
| The sun in the morning | Shone from the east, leaning from the south |

- **Not seen:** noses clearly enough to say which way they point, the real mouse moving the hand, the sun at noon, and a saved world opened after the change. A saved world holds places in the simulation, which did not change.

## For you to try

- Does the hand follow the mouse as it did before?
- Do noses point the way wembits walk?

## Questions

None. This settles question 1 of report 0102.
