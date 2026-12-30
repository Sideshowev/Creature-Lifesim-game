# Report 0156: moments never seen on film

## Done

- `SimWembitActor.cpp`: one that lies down, asleep or dead, is tilted with the ground under it.

## Seen, and left as it is

- A sleeper that is frightened awake is on its feet within about a third of a second, turns
  round and runs.
- Two that stand 0.4 m apart face to face do not go through each other.
- Up and down the ramp they walk upright. Facing down, the feet stand about 1 cm higher
  above the boards than on flat ground, because the legs do not reach for the slope.

## Not done

- Not filmed: a wembit that goes round a thing, and two that meet in a doorway or on the
  ramp.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0156.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 261 run, 0 failed. The simulation did not change, so the behaviour
  checks were not run.
- A test script, not in this commit, filmed the scenes, before and after the change. It put
  the wembits in their places, and on the ramp it moved them itself. The fright was real:
  the script gave the sleeper pain and fear, and the rest was its own doing.
- Asleep on the ramp, feet and head are now as high above the boards as on flat ground, if
  one allows for the wembits' growth between the two scenes.
- Not tested: one that lies dead on the ramp.

## Questions

- None.
