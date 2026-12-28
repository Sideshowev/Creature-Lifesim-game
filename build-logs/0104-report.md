# Brief 0104 Report

Written by the reviewer (Claude), who also ran everything below. The local model wrote most of the `.cpp` code from the reviewer's work sheets, and it was sent back once with corrections.

## Done

- `SimHud.h`, `SimHud.cpp`: speech, the wembit card, notices, the typed line and `Paused`. Header by the reviewer, code by the local model. The reviewer corrected `SimWorld::NoCreature` in four places, and rewrote how the line of heard words is drawn.
- `SimPlayerController.h`, `SimPlayerController.cpp`: typing, choosing, following, notices and what is being watched. Header by the reviewer, code by the local model. The reviewer added the capital letter for names.
- `SimGameMode.cpp`: `HUDClass`. By the reviewer.

`ReadCard` is not called anywhere in this job. No module, asset or setting was changed.

## Different from the brief

1. **The follow camera is eased.** It glides towards its place behind the wembit. Set exactly in every frame, it would swing right round each time the wembit turns.
2. **Only the last thing each speaker said is shown.** The world remembers what was said for five seconds, and two lines from one speaker would be drawn over each other.
3. **A name gets a capital first letter.** Typed letters are all lower case, and the brief expects the card to say `Bramble`.
4. **Heard words are split over lines,** six on each, so a wembit with many words does not run off the screen.
5. **The card also says `Dead`** for a dead wembit whose body is still there.

## Not done

- Nothing in the brief was skipped, except that no person has tried it.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0104.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.** Nobody has used a real mouse or keyboard.

- `run-tests.ps1`: 221 run, 0 failed.
- **Scripted run.** A temporary script in `SimPlayerController.cpp` sent key and button events to the controller and chose where the hand was. It was taken out afterwards and is not in this commit.

| Action | Result |
|---|---|
| Look away until an egg hatches | One notice, `A wembit hatched`, at the top right |
| N | The camera went there, and the notice was no longer unseen |
| Tab, Enter, `name bramble`, Enter | The card said `bramble` |
| Type `toy` and a P, take the P back, Enter | The game did not pause, and `toy` was shown above the hand |
| F, then five seconds | The camera stayed 620 units behind and 400 above |
| W while following | Following stopped |
| Middle button on empty ground | Nobody was chosen |
| Tab five times with four living | 0, 1, 2, 3, and round to 0 |

- Pictures from that run show the card, the typed line, `toy` above the hand, and the notice.
- **Not run in the game:** the capital letter for names was added after this run. It was only built.
- **Not seen:** a wembit speaking, a notice of an egg, trouble or a death, and the lines of the card that need a tool.

## For you to try

- Is the text big enough to read?
- Does the follow camera feel calm, or too slow to keep up?
- Type to a wembit for a while. Does what it says back show up well?

## Questions

1. When the camera looks at nothing but the black outside the valley, Unreal writes a red warning about lighting on the screen. It is the engine's own message for developers. It should go once there is a sky. No setting was changed for it.
