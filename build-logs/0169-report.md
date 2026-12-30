# Report 0169: turning round before walking off

## Done

- `SimWembitActor.h`, `SimWembitActor.cpp`: a wembit that sets off another way turns round first, head before body, and
  then walks. The drawn one stays up to 14 cm behind the simulated one while it turns, and then catches up at 30 cm a
  second. In tag and in fear it turns as quickly as before.

## Not done

- The first version made the wembit stand still in the simulation while it turned. It was taken out. In the gate test's
  scene, run with 200 seeds, 82 creatures got to eat within a minute instead of 116. In 36 valleys of 8 hours they
  walked about 7 % less. The test `Gate_CreaturesWalkThroughOnlyOnceItIsOpen` had failed because of it, and was right.
- A tool in the arms: tools are not loose things in the simulation, so a wembit cannot pick one up.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. The output is in `build-logs/0169.txt`.

## Tested

- All 274 tests: 0 failed.
- Filmed starts and turns, 8 pictures each about 0.1 s apart, before and after. 9 of the moments were looked at closely
  after the change.
- Filmed staged: a baby that hugs a fruit, a grown one with a bun, and one that carries a ball out through a doorway.
  All three look right. In the doorway the world was paused and the script moved the wembit, so it is not a real walk.
- The 16 behaviour checks were not run on the final version, because the simulation is the same as in 0168.
- Not tested: a turn while carrying something, a turn on the ramp or close to a wall, where it is drawn up to 14 cm
  from where it is.

## Questions

- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
