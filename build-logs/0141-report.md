# Report 0141: wembits notice a death

## Done

- `SimWorld.h/.cpp`: `AreKin` and `FindDeathNear`. `CanWalk` says no beside a fresh death.
- `SimWembitActor.h/.cpp`: `ShowMourning`, and a body that dwindles on a raised floor.
- `SimWembitAnim.h/.cpp`: `Mourn`.
- `SimBreedingTests.cpp`: a death is mourned, and longer by the family.

## Not done

- The sadness is only shown. It changes no drive, and a wembit learns nothing from it.
- A mate is not family here, as the world does not remember couples.
- Nobody comes from further away to see.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0141.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 244 run, 0 failed. One is new.
- Behaviour checks: 16 run, 0 failed.
- A test script, not in this commit, filmed a death with others close by, and a body that
  dwindled in a tree house. The script put the wembits there and set the health to nothing.
- Not tested: a body on a ramp, a family that comes back within the 2 minutes, and what a
  Snaggle's kill looks like with others near.

## Questions

- None.
