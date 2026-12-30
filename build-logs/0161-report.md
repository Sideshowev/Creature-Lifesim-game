# Report 0161: carried things turn with the wembit

## Done

- `SimWembitActor.cpp` tells `SimValleyActor` how far a carrier's model turned in each frame, and
  `SimGrowthActor.cpp` draws the thing turned by as much. It keeps that turn when it is put down.

## Not done

- The turn is not saved with the world. After loading, things face as they did before this job.
- Tools and eggs that are carried do not turn. They are drawn elsewhere.
- The simulation did not change.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0161.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 263 run, 0 failed. The behaviour checks were not run, since the simulation did
  not change.
- A test script, not in this commit, ran the test world for 40 hours to find moments, then ran it
  again and filmed ten of them, eight pictures each:
  - A ball over the head of a wembit that turns: its stripes turn with the wembit.
  - Two meetings in a doorway and one on the ramp: they turn aside and pass. A second one on the
    ramp was hidden behind the railing.
  - A wembit goes round a plant. A second case was hidden behind the plant.
  - Two wembits beside a Snaggle with an orange: it drops the orange and leaves.
  - Tag in a cottage: only the one that chases was in the picture, and it mostly stood. This does
    not show much.
- Not tested: a slap of a sleeping Snaggle, and close pictures of the moment a thing is picked up
  or put down. From the code, it goes between the floor and the head at once.

## Questions

- None.
