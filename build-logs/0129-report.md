# Report 0129: every wembit in its own coat

## Done

- `SimWembitActor.h/.cpp`: dresses each wembit from its genes when it first appears.
- `SimWembitAnim.h/.cpp`: the size of ears, feelers and tail.
- Three new materials, on the main PC only. They work out from the painted color what
  is coat, what is dapple and what is skin, and dye the first two.

## Not done

- Two genes for looks still do not show: the length of the fur and the build.
- Children do not get a child's proportions. They are full-sized, as before.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0129.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 241 run, 0 failed. Nothing in the simulation changed. The
  behaviour checks were not run again for that reason.
- A test script, not in this commit, put the five starters and five wembits with
  made-up genes in a meadow and took pictures. The starters look as described. The
  made-up ones were blue, russet, lilac, teal and dark grey.
- 4.1 ms a frame with 16 wembits.
- Not tested: a real family over generations; the game without the new materials;
  more than 16 wembits. Each wembit now has three materials of its own, which costs
  more drawing in a crowd.

## Questions

- None.
