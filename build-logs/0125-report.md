# Report 0125: the first Snaggle

## Done

- `SimCore/Private/SimSnaggle.cpp` (new), `SimWorld.h/.cpp`: the Snaggle's needs,
  memory of food, den, warnings and trust. Wembits sense it as a Critter.
- `SimSaveFields.h`: Snaggles, the switch and what the hand laid down last are saved.
- `SimPlay.h/.cpp`: the mouse finds, scratches and slaps it, and it moves smoothly
  between steps.
- `SimOpenValley.h/.cpp`: its den, at the far corner of the Tangle.
- `SimValleyActor.h/.cpp`: draws it from plain shapes. New worlds get one.
- `SimSettingsPage.h/.cpp`, `SimPlayerController.cpp`: a line that switches it off
  and on. Two lines of the key list became one, to make room.
- `SimSnaggleTests.cpp` (new): 8 tests.

## Not done

- It cannot hurt anybody. That is a later job.
- Its 3D model is not in the game. It has no skeleton yet.
- Worlds from before this job have no Snaggle, and there is no way to add one.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0125.txt`: 125 warnings, all C4251. There were 102 before.

## Tested

- Simulation tests: 236 run, 0 failed.
- Eight trials of 24 game days: 6 and 16 wembits, two seeds each, with and without
  it. Every wembit lived in all eight.

  | Wembits, seed | Hungry without, with | Food lying about without, with |
  | --- | --- | --- |
  | 6, seed 1 | 0.3%, 0.1% | 41.5, 40.5 |
  | 6, seed 2 | 2.1%, 0.5% | 41.5, 40.6 |
  | 16, seed 1 | 4.5%, 5.0% | 18.2, 15.3 |
  | 16, seed 2 | 3.2%, 4.1% | 17.9, 15.5 |

- In those trials it took about 19 bites and gave 12 to 27 warnings a day, and slept
  29% of the time. Among 16 wembits its own hunger reached 0.94 and 1.00 at worst.
- A world of six wembits saved by the code of job 0124 was opened by this code and
  ran for another hour. It has no Snaggle.
- A test script, not in this commit, played the game: pictures of it roaming,
  warning, eating and asleep, and the setting switched off and on. 6.1 ms a frame.
  After that only two size checks in `SimSaveFields.h` changed; the game was built
  and not played again.
- Not tested: its movement in motion, since only pictures were seen; a real mouse on
  it in the game; trials with eggs and young; more than one Snaggle.

## Questions

- None. With many wembits and little fruit it gets very hungry. Hunger does not harm
  it yet. That has to be settled before it can raid or fight for food.
