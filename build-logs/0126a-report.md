# Report 0126a: the right names for places

This branch also joins the newest shared work: `job/0128-wembit-alive`,
`fix/checks-after-0126` and `gserver/0201-plants-fruit-toys`. All three joined
without conflicts.

## Done

- `SimOpenValley.h/.cpp`: `NameOfPlace`.
- `SimHud.cpp`: the wembit list uses it, with "at". `PlaceName` is gone. A Snaggle is
  called a Snaggle.
- `SimDeveloperPages.cpp`: the areas page and the event log use it. `AreaName` is gone.
- `SimOpenValleyTests.cpp`: one test, for every place in both valleys.

## Not done

- Nothing in the brief was left out.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0126a.txt`: 125 warnings, all C4251, as before.

## Tested

- `run-tests.ps1`: 241 run, 0 failed.
- `run-checks.ps1`: 16 checks run, 0 failed.
- A test script, not in this commit, played the game and took pictures of the wembit
  list, the areas page and the event log. All three named the places as the brief says.
- The joined game shows GSERVER's bushes, fruit and toys with the real Snaggle and
  wembits. 3.7 ms a frame.
- Not tested: an old save opened in the game. The test covers the old valley's names.

## Questions

- An old valley with six or more added rooms has ten areas, so it would be named as an
  open valley. The brief's rule is followed as written. The game cannot add rooms yet.
- "At the south meadow" is what the brief asks for. "In the south meadow" reads better.
