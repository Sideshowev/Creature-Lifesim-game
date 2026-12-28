# Brief 0114: the family log's line

- **Status:** open
- **Branch:** `job/0114-family-line`
- **Depends on:** brief 0113
- **Unreal version:** 5.9

## Goal

The family log shows "its parents, children and line" (scope doc, Step 10:
Caretaker tools). The card has the parents and a number of children. The line is
not shown anywhere.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new
`SimFamilyPage.h` and `SimFamilyPage.cpp`; `SimPlayerController.h`,
`SimPlayerController.cpp`, `SimHud.cpp`. Also `build-logs/0114.txt` and
`build-logs/0114-report.md`.

## What to build

1. **G** opens and closes the family log for the chosen wembit, once the tool is
   found. With nobody chosen it says how to choose, like the other tools' pages.
2. The page shows its mother and father, the parents of each, then every child
   it has had, and how many grandchildren. Each wembit has its name, its sex if
   the line does not already tell it, and whether it lives.
3. A wembit from the first eggs has no parents, and the page says so.
4. The kit names the key.

## Do not

- No change to the simulation, or to the card.
- No jumping to a relative from the page. That can come later.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] The page has been seen for a wembit from the first eggs and for one with
      grandparents, a dead relative and a child.
- [ ] G does nothing before the tool is found.

## Notes for the reviewer

- It reads the life records, which stay after a body is gone.
- A grandchild through two children counts once.
