# Report 0139: courtship and laying an egg can be seen

## Done

- `SimCreature.h/.cpp`: `IsLaying`. `SimWorld.cpp`: `CanWalk` says no while she lays,
  unless her fear is 0.4 or more.
- `SimWembitActor.h/.cpp`: `ShowBreeding`, and the steps towards a mate and off an egg.
- `SimWembitAnim.h/.cpp`: `Court`, `CourtSway`, `Belly`.
- `SimEggActor.cpp`: an egg grows from half its size.
- `SimBreedingTests.cpp`: a mother keeps still to lay unless she is afraid.

## Not done

- Courting lasts the 3 seconds that the simulation takes to mate, and a moment after.
- The steps are only shown, so near a wall or a thing they may go into it.
- A mother who is asleep or frightened lays without any of this.
- The father does not come to see the egg.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0139.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 242 run, 0 failed. One is new.
- Behaviour checks: 16 run, 0 failed. In "Individuals" one pair of twins of four missed its
  mark, which that check allows.
- A test script, not in this commit, filmed a pair courting, a calm mother before, during
  and after laying, and one that fled from the Snaggle and laid on the way. The script
  raised the urge to mate once, so that a pair was soon found.
- Not tested: courting and laying in a cottage or a tree house, or beside a wall, and an
  egg halfway through its growth.

## Questions

- None.
