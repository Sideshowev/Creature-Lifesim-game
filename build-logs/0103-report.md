# Brief 0103 Report

Written by the reviewer (Claude), who also ran everything below. The local model wrote the `.cpp` code from the reviewer's work sheets.

## Done

- `SimCaretakerPawn.h`, `SimCaretakerPawn.cpp`: the camera, with `Fly` and `Look`. Header by the reviewer, code by the local model.
- `SimPlayerController.h`, `SimPlayerController.cpp`: mouse, keys and the hand. Header by the reviewer, code by the local model. The reviewer added braces and indentation.
- `SimValleyActor.cpp`: the two new rows, and the hand and its cone drawn. By the local model.
- `SimGameMode.cpp`: uses the two new classes. By the local model.

`SimValleyActor.h` did not need to change. No module, asset or setting was changed.

## Different from the brief

1. **The left button's release counts while looking round.** The brief skips steps 3 to 5 while the right button is held. A release in that time would be lost, and the hand would keep hold of what it carries. Only the release was moved out; the hand still does not move or press while looking.
2. **A pointing hand is lifted above the thing it points at.** With the brief's fixed heights the hand and its cone were hidden inside a plant, which is 1.2 metres tall. Over low things the heights are the brief's.

## Not done

- Nothing in the brief was skipped, except that no person has tried it. See below.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0103.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in 0101 and 0102.

## Tested

**Not tested by hand.** Nobody has used a real mouse or keyboard.

- `run-tests.ps1`: 221 run, 0 failed. It was run before the hand was lifted, which touched no simulation code.
- A run with `-SimShot` ended by itself with exit code 0 and 15 `LogSimValley` lines. This was also before the lift.
- **Scripted run.** The reviewer put a temporary script into `SimPlayerController.cpp` that sent key and button events to the controller and chose where on the screen the mouse was. It was taken out afterwards and is not in this commit. What the log said:

| Action | Result |
|---|---|
| Hold still over a plant | The hand pointed at the plant |
| Press on a toy, move, let go | `PickedUp`, `PutDown`; the toy went from X 3.00 to X 4.51 |
| Let go of the left button while the right is held | `PutDown`, and the hand was empty |
| Quick click on a wembit | `Slapped` |
| Rub a wembit for three seconds | `Scratched`, twice |
| P, then P again | The world's clock stood still, then ran on |
| W for one second | The camera moved 800 units |
| Right button and sideways mouse movement | The camera turned, with no roll |

- A second scripted run, after the lift, took a picture of the hand and cone above the plant.

The script replaced the mouse's place on the screen and fed in mouse movement. So the real mouse cursor, `DeprojectMousePositionToWorld` and the way round when `GetInputMouseDelta` stays at zero have not been seen working.

## For you to try

- Rub, click, carry and point with the real mouse. Does the hand sit where you expect under the cursor?
- Hold the right button and look round. Is it too fast or too slow, and does up go up?
- Is 800 units a second a good flying speed?

## Questions

- None that block the next job.
