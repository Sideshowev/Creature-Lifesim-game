# Report 0135: look at the movement in motion, and fix falling asleep

## Done

- `SimWembitAnim.h/.cpp`: sitting, curling up and stretching.
- `SimWembitActor.h/.cpp`: when each of them shows, and how high the body is meanwhile.

## Not done

- A wembit that walks off as soon as it wakes slides a little while it gets up, for up
  to 0.9 seconds. The simulation lets it walk at once.
- A dead wembit lies curled up too, as it uses the same movement.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0135.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 241 run, 0 failed. Nothing in the simulation changed.
- A test script, not in this commit, filmed rows of 12 frames: walking, running, turning
  on the spot, eating, a push, a slap, falling asleep and waking up. For the last two
  the world was frozen, so that the wembit stayed where it was.
- Walking, running, eating and the slap looked right and were left as they were. The
  row for turning only caught a small turn, and the row for the push says little.
- Falling asleep was filmed from the ground: after a correction no gap shows below the
  sitter.
- The frame time was not measured again.
- Not tested: a hatchling or a stocky wembit that sits down; sleep on a bed; the end of
  the stretch.

## Questions

- None.
