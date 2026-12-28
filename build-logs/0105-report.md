# Brief 0105 Report

Written by the reviewer (Claude), who also ran everything below. The local model wrote the `.cpp` changes from the reviewer's work sheets, which gave much of the code in full. Each file built at the first try. The reviewer wrote the header changes.

## Done

- `SimValleyActor.h`, `SimValleyActor.cpp`: the shelf of worlds, opening, starting and saving. A world is saved when a save is due, when another is opened, and when the game closes.
- `SimPlayerController.cpp`: F5 for the list, 1 to 9 to open a world, 0 for a new one. The game is paused while the list shows.
- `SimHud.cpp`: the list, and the message when a save fails.
- `SimPlayerController.h`, `SimHud.h`: declarations for the above. **The brief does not list these two headers,** but the work could not be done without them.

No module, asset or setting was changed.

## Different from the brief

1. **If the world in play cannot be saved, no other world is opened.** Leaving it would lose what happened since its last save.
2. **The world in play is marked `(this one)`,** with its hours and living as they are now, not as last saved.
3. **With more than nine worlds, only the newest nine are listed.** There is one number key for each. Older ones stay on the disk but cannot be opened from the list.
4. **F5 is kept from Unreal,** which uses it for a developer view in this kind of build.

## Not done

- Nothing in the brief was skipped, except that no person has tried it.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0105.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.** Nobody has used a real mouse or keyboard.

- `run-tests.ps1`: 221 run, 0 failed.
- **Closing and starting again,** with the finished code. The game ran for about two minutes, was closed by its window, and was started again. The last line of the first run and the first line of the second:

```
LogSimValley: Display: 0.03 hours, 3 living, 3 eggs
LogSimValley: Display: 0.04 hours, 3 living, 3 eggs
```

- `Saved/Worlds/` held `world-1.world`, and Git did not list it.
- **Picture run** (`-SimShot`), closed after 20 seconds of play: no world was saved.
- **Scripted run.** A temporary script in `SimPlayerController.cpp` sent the keys. It was taken out afterwards and is not in this commit.

| Action | Result |
|---|---|
| F5 | The list showed, and the game paused |
| Open a broken world | Nothing changed, and the list stayed |
| 0 | A new world at 0 seconds |
| Hold a toy and open the first world | It went on from 132 seconds, with nothing in the hand |
| Go back to the new world | It went on from where it was left |
| 0 while the folder could not be written to | The message showed, and the player stayed in their world |
| Save again once it could be written to | It worked, and the message went |

- One save took 0.6 ms, with a young world of three wembits and three eggs. An old, full world was not measured.
- In the test with the blocked folder the list showed no worlds. The block most likely stopped reading as well as writing. A disk that is really full was not tried.
- **Not seen:** the save that comes by itself after five minutes of play. No run was that long.

## For you to try

- Play for more than five minutes, close the game, and see that your world goes on.
- Is the list easy to read over the valley? It has no background, and it covers the eggs.

## Questions

1. Hours have one decimal, as the brief asks, so a new world says `0.0 hours` for its first three minutes. Would minutes be better for a young world?
