# Report 0136: the Snaggle reacts to the hand, lies down to sleep and eats properly

## Done

- `SimSnaggleAnim.h/.cpp`: the new movements.
- `SimSnaggleActor.h/.cpp`: when each of them shows. `ShowTouches` is new.

## Not done

- The bites go by a clock of 1.5 seconds, as long as a bite takes in the simulation, but
  they are not tied to the moment that the food gets less.
- A Snaggle that is touched while it sleeps does not show it.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0136.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 241 run, 0 failed. Nothing in the simulation changed.
- A test script, not in this commit, filmed rows of 12 frames: walking, a warning, a
  charge, eating, a scratch with and without trust, a slap, lying down and getting up.
- Some of it was staged by the script: it set the trust, froze the world for the touches,
  put the Snaggle to sleep by day so that it could be seen, and moved it back 3 metres
  for a longer charge.
- Walking, the warning and the charge were left as they were. A bush hid part of the
  warning, and part of the face in the scratch and slap rows.
- After the last film of lying down, the eyes were made to shut sooner. That was not
  filmed again.
- Not tested: the thumping foot and the breath close up, and the frame time.

## Questions

- None.
