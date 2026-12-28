# Brief 0109: the word log, the chem scanner and the brain scanner

- **Status:** open
- **Branch:** `job/0109-scanner-pages`
- **Depends on:** brief 0108
- **Unreal version:** 5.9

## Goal

The three deeper tools show what they read (scope doc, Step 10: Caretaker
tools). The simulation has the readings, each behind its tool. This job gives
each a page for the chosen wembit.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new
`SimScanMemory.h` and `SimScanMemory.cpp`; `SimPlayerController.h`,
`SimPlayerController.cpp`, `SimHud.h`, `SimHud.cpp`. Also `build-logs/0109.txt`
and `build-logs/0109-report.md`.

## What to build

1. **T, the word log:** each word the chosen wembit knows and what it means to
   it. A word it is not sure of says `perhaps`.
2. **C, the chem scanner:** a small graph for each of the twelve chemicals, over
   the last ten minutes at most. Readings are taken every five seconds of the
   world's time, for every living wembit, from when the scanner is found.
3. **M, the brain scanner:** what it looks at, what it feels most, what it does,
   the two actions that pulled hardest, and its last few decisions.
4. A key does nothing until its tool is found. With no wembit chosen the page
   says how to choose one. The kit names the keys.
5. No code names on the screen, such as `UrgeToMate` or `StoredFood`.

## Do not

- No score or progress bar for teaching (scope doc, Step 10): the word log shows
  no strength in numbers.
- The readings are not saved with the world. No change to the simulation.
- No UMG, Slate or assets.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] Each page has been seen with a living wembit, and each key does nothing
      without its tool.

## Notes for the reviewer

- Opening another world must forget the readings of the one before.
- A wembit that has died keeps its graph for as long as its body is there.