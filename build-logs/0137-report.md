# Report 0137: an egg that rocks, cracks and hatches

## Done

- `SimEggActor.h/.cpp`, new: builds the shell in two halves, gives it the colours of the
  one inside, and shows the rocking, the crack and the empty shell.
- `SimWembitActor.h/.cpp`: a hatchling starts sitting in its shell.
- `SimValleyActor.h/.cpp`: `HidePlainEggs`, so that the plain ball is not drawn too.
- `SimGameMode.cpp`: puts the egg actor in the world.

## Not done

- A lighter Snaggle for far away was planned for this number. It was measured first:
  3.60 and 3.73 ms a frame with the Snaggle, 3.71 and 3.52 without it, seen from 12
  metres. There is one Snaggle, and nothing to gain, so it was not made.
- The simulation lets a hatchling walk at once. If it does, it leaves its shell without
  sitting in it first.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0137.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 241 run, 0 failed. Nothing in the simulation changed.
- A test script, not in this commit, filmed the first egg of a new world from its last
  seconds until the hatchling had walked off. Feet and ears poked through the shell at
  first; that was mended and filmed again.
- Not tested: an egg that hatches while it is carried, an egg that waits because the
  valley is full, a game opened just as an egg hatches, and the shell going away at the end.

## Questions

- None.
