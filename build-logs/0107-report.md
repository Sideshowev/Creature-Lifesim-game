# Brief 0107 Report

Written by the reviewer (Claude), who also wrote the brief and ran everything below.

## Done

- `SimPlayerController.h`, `SimHud.h`: by the reviewer.
- `SimPlayerController.cpp`: the pages, the marker and going to a line. By the local model from the reviewer's work sheet, which gave most of the code.
- `SimHud.cpp`: the two pages. By the local model in the same way. It drew the pages under the speech and the notices, and the reviewer moved them on top. The reviewer also made the plate wider and changed some wording, as below.

No module, asset or setting was changed.

## Different from the brief

- A wembit from the first eggs has no parents, and its record says `from the first eggs`.

## Not done

- Nothing in the brief was skipped.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0107.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.**

- `run-tests.ps1`: 221 run, 0 failed.
- **Scripted run,** with two wembits and four eggs. The script is not in this commit.

| Action | Result |
|---|---|
| Type `name lorr` | No page opened, and the card said `Lorr` |
| L, then Up on the first line | The list showed, and the marker stayed on the first line |
| Down, Enter | The camera went to the second wembit, and it was chosen |
| Down 40 times | The marker stopped at the last line |
| Enter on an egg | The camera went there, and the chosen wembit stayed chosen |
| R, Escape, L then R, F5 | Each did what the brief says |
| 26 lines, marker at the end | The page showed the last 15 |

- Pictures of both pages, in the light of noon, could be read well.
- **Not run in the game:** after the run the reviewer changed the heading to `Wembits and eggs`, `in the Terraces` to `on the Terraces`, and the text for the first eggs. This was only built.
- **Not seen:** a record of a dead wembit or of one with parents, and a list that gets shorter while it shows.

## For you to try

- Are L and R good keys for these pages?
- Is the list easy to use with the arrow keys, or should the mouse work too?

## Questions

None.
