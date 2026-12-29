# Brief 0116: developer mode, the first two pages

- **Status:** open
- **Branch:** `job/0116-developer-mode`
- **Depends on:** brief 0115
- **Unreal version:** 5.9

## Goal

"Our full views stay reachable through a developer mode that is off by default,
for add-on makers and curious players" (scope doc, Step 11). This is the mode
and the first two views in it: the area view and the event log. No caretaker's
tool shows either.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new
`SimDeveloperPages.h` and `SimDeveloperPages.cpp`; `SimSettingsPage.h`,
`SimSettingsPage.cpp`, `SimPlayerController.h`, `SimPlayerController.cpp`,
`SimHud.cpp`. Also `build-logs/0116.txt`, `build-logs/0116.png` and
`build-logs/0116-report.md`.

## What to build

1. The World settings page has a line for developer mode. Left turns it off,
   Right turns it on. It is off each time the game starts, and is not saved
   with the world.
2. In developer mode V opens the area view: each area's light, warmth and
   smells, and the wembits, eggs and food in it. Out of it V does nothing.
3. In developer mode H opens the event log, the newest first: every scratch and
   slap, word, hatching and death, with its time. Out of it H does nothing.

## Do not

- No change to the simulation or the save. The pages only read.
- Do not give the caretaker any tool. Developer mode must not touch the kit.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] In a scripted run V and H do nothing at first, and open their pages once
      the mode is on. The kit is the same before and after.

## Notes for the reviewer

- Later jobs: the genome view, the world graphs, and the caretaker's views for
  any wembit without the tools.
