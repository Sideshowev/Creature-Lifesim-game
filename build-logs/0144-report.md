# Report 0144: wembits play tag

## Done

- `SimWorld.h/.cpp`: `MayPlay`, `BeginPlay`, `Play` and `EndPlay`.
- `SimSaveFields.h`: seven new fields at the end of the creature's list, and its new size.
- `SimWembitActor.h/.cpp`, `SimWembitAnim.h/.cpp`: the hop, the arms thrown out (`Cheer`),
  a happy face, and eyes on the other one.
- `SimBreedingTests.cpp`: two children play, swap, stop by themselves, and stop at once for
  a fright, a scratch or a death.

## Not done

- Only two play at a time, and only tag.
- Friendships are not remembered. They play with whoever is nearest.
- A mind goes on choosing actions during a game. It can learn a little from that, as the
  game makes it less bored whatever it had chosen. On screen that choice can still move
  the arms.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0144.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 247 run, 0 failed. One is new.
- Behaviour checks: 16 run, 0 failed.
- Measured with four kept fed and rested in one meadow, four times for an hour: a grown one
  played 9 games an hour, a child 18. That is 4 and 6 % of their time.
- The new size of the creature was measured on Windows, not on Linux.
- A test script, not in this commit, filmed the hops and the chase. It put two bored ones
  together, and made the hop at the start last longer for the camera.
- Not tested: a game indoors, in a tree house or beside a toy, a word that ends one,
  loading an old save, and what play does in a hungry valley.

## Questions

- None.
