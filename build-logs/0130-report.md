# Report 0130: young, grown and old

## Done

- `SimWembitActor.h/.cpp`: size, shape and grey change bit by bit towards the
  wembit's stage of life. The gene for build is used.
- `SimWembitAnim.h/.cpp`: the size of the head, the width of the body and the stoop.

## Not done

- The gene for the length of the fur still does not show. The hairs of the model carry
  no mark that tells a tip from a root.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0130.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 241 run, 0 failed. Nothing in the simulation changed.
- A test script, not in this commit, took pictures of a hatchling, a child, an adult
  and an old wembit, and of a slim, a middle and a stocky adult.
- One hatchling was made a child. On screen it grew from 0.45 to 0.74 of a standard
  adult in about 24 seconds, evenly.
- 3.8 ms a frame with 13 wembits.
- Not tested: an adult turning old on screen; the slip of the feet with a stocky or
  slim build; lying down with a hatchling's head.

## Questions

- None.
