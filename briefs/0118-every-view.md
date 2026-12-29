# Brief 0118: every view in developer mode

- **Status:** open
- **Branch:** `job/0118-every-view`
- **Depends on:** brief 0117
- **Unreal version:** 5.9

## Goal

"Our views are for designing and tuning. They show everything, for any
creature, at any time" (scope doc, Step 11). The caretaker's tools already draw
the drives, chemicals, decisions, words and family. In developer mode they need
no tool.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new `SimViews.h` and
`SimViews.cpp`; `SimScanMemory.h`, `SimScanMemory.cpp`,
`SimPlayerController.cpp`, `SimHud.h`, `SimHud.cpp`, `SimSettingsPage.cpp`. Also
`build-logs/0118.txt`, `build-logs/0118.png` and `build-logs/0118-report.md`.

## What to build

1. In developer mode the card shows health, age, drives, family and words, and
   T, C, M and G open their pages, whatever is in the kit.
2. With the mode off, all of it needs its tool again, and what was read
   without one is forgotten.

## Do not

- No tool goes into the kit, and the tools still lie in the valley to be found.
- No change to the simulation or the save.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] In a scripted run with an empty kit the four pages stay shut, open once
      the mode is on, and are shut again after it. The kit stays empty.

## Notes for the reviewer

- The brain view of the scope doc, a grid of cells for each part, is a later job.
