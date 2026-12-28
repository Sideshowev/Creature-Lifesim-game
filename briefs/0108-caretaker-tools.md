# Brief 0108: the caretaker's tools

- **Status:** open
- **Branch:** `job/0108-caretaker-tools`
- **Depends on:** brief 0107
- **Unreal version:** 5.9

## Goal

The tools the Sennow left lie in the valley, and the caretaker finds them (scope
doc, Step 10: Caretaker tools). The simulation has all the rules. This job puts
the tools in new worlds, shows them, and gives the caretaker a kit and the
beacon.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`:
`SimValleyActor.cpp`, `SimPlayerController.h`, `SimPlayerController.cpp`,
`SimHud.h`, `SimHud.cpp`. Also `build-logs/0108.txt` and
`build-logs/0108-report.md`.

## What to build

1. A new world gets the tools and the case with `SimWorldKit::AddToolTypes` and
   `PlaceTools`. A world saved before this job has none.
2. A tool and the case each get a look of their own, in the same colour family.
3. When the hand takes a tool, `You found the health scanner` shows for six
   seconds.
4. K shows and hides the kit, a page like the list and the records: the tools
   found so far, and what each one does. With none, a line that says so.
5. B sounds the beacon, if the caretaker has it and the game is not paused.
6. On the card, health and the six drives are bars, as the scope doc asks.

## Do not

- Nothing tells the player where a tool lies, or how many are left.
- The views of the word log, the chem scanner and the brain scanner are the next
  job. Until then the kit says what they are for.
- No sealed hall yet. No change to the simulation, no UMG, Slate or assets.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] The hand takes the health scanner, the drive scanner and the beacon, and
      the card and the kit show it.
- [ ] B does nothing before the beacon is found, and is heard after.

## Notes for the reviewer

- Opening a world must not announce the tools already in its kit.
- The scanner lies on the ground and is small: is it easy enough to point at?