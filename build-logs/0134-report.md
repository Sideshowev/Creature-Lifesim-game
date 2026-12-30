# Report 0134: wembits blink and breathe

## Done

- `SimWembitActor.h/.cpp`: when each wembit blinks and breathes.
- `SimWembitAnim.h/.cpp`: sets the eyelids from the model's own blink animation, and
  swells the chest.

## Not done

- Nothing was left out. When a wembit blinks is random and only for show, so it does
  not repeat with the same world.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0134.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 241 run, 0 failed. Nothing in the simulation changed.
- A test script, not in this commit, took pictures of one wembit breathing out and in,
  in a blink, under a scratch and at a slap, and of one asleep.
- Seconds between the blinks of one wembit, in two runs of 22 seconds:
  2.6, 3.2, 6.1, 3.1, 3.1 and 0.3, 0.3, 4.3, 0.3, 2.0, 2.6, 5.8, 0.3, 3.1.
  In the second run it blinked twice in a row more often than the 15 in 100 that is set.
- The breath was compared in two pictures: chest, arms and head move a little.
- 3.6 ms a frame.
- Not tested: the slow blink of a sleepy wembit; the fast breath after a run or in a
  fright, seen from close by; falling asleep and waking up in motion.

## Questions

- None.
