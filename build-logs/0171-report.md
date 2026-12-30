# Report 0171: hungry and bored show from afar

## Done

- `SimWembitAnim.h`, `SimWembitAnim.cpp`: two new movements. Hungry: rubs its belly and doubles over about every three
  seconds, ears down. Bored: rocks from side to side, lolls its head, swings its tail and kicks its feet when it sits.
- `SimWembitActor.cpp`: they show while a wembit has nothing else to do. A hungry one no longer sits down.

## Not done

- Sleepy and hurt still look alike from afar: both sit bent over with the face down. Scared stands almost as still as
  a calm one that has not sat down yet. Those are the next ones to do.
- The Snaggle's moods were not looked at.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths: succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0171.txt`.

## Tested

- All 274 tests: 0 failed.
- Filmed with the world paused and the body chemistry set by the script: calm, happy, hungry, sleepy, bored, hurt,
  scared and cross side by side, all grown and with the same fur. Close up before and after. The first film from afar
  was from nearer the ground than the follow camera, so there is no exact before picture from its place.
- The first tries had the paws at the chin instead of on the belly. That is put right.
- Judged from still pictures, by the one who made it. Nobody else has tried to name the moods.
- Not tested: children and babies in these two moods, and the change to walking off in live play.
- The 16 behaviour checks were not run, because the simulation is the same as in 0168.

## Questions

- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
