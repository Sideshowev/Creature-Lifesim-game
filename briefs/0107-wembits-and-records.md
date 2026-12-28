# Brief 0107: the list of wembits, and the records

- **Status:** open
- **Branch:** `job/0107-wembits-and-records`
- **Depends on:** brief 0106
- **Unreal version:** 5.9

## Goal

Two screens the caretaker has from the start (scope doc, Step 10: Screens in the
core game). The creature list shows every living wembit and egg, and picking one
goes there. The records show every wembit that has lived.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`:
`SimPlayerController.h`, `SimPlayerController.cpp`, `SimHud.h`, `SimHud.cpp`. Also
`build-logs/0107.txt` and `build-logs/0107-report.md`.

## What to build

1. L shows and hides the list, R the records. One takes the place of the other.
   Escape hides both, and so does F5.
2. Up and Down move a marker, and stop at the ends.
3. Enter on the list goes to the marked wembit or egg and hides the list. A
   wembit is chosen as well, so its card shows. On the records Enter does nothing.
4. The world goes on while a page shows, and the other keys keep working.
5. A line of the list: name or `no name yet`, life stage, place. An egg: `An egg`
   and its place. From `FPlaySession::ReadRoster`.
6. A line of the records, the newest first: name, sex, parents, how long it
   lived, and how it died or `alive`. From `FWorld::GetRecordAt`.
7. At most 15 lines at once. The page moves along with the marker. A dark
   plate behind the lines keeps them readable by day.

## Do not

- Nothing a tool should tell: no health, drives or age on the list.
- No change to the simulation. No UMG, Slate or assets.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] L, Down, Enter goes to the second line's wembit or egg.
- [ ] A picture of each page, readable by day.

## Notes for the reviewer

- The list can get shorter while it shows. The marker must stay inside it.
- Typing an L or an R in a word must not open a page.