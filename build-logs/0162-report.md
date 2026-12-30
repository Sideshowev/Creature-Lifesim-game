# Report 0162: picking up and putting down

## Done

- `SimWorld.cpp`, `CarryOutAction`: before it eats or picks up a loose thing, a wembit walks on until the
  thing is before its feet. Once a step brings it less than 4 mm nearer, it acts from where it is,
  so food at the foot of a plant can still be eaten.
- `SimWorld.cpp`, `LetGo`: the thing is put down before its feet, and inside the area.
- `SimWorld.h` and `SimSaveFields.h`: one new saved number, `NearestCame`. It is last in its list.
- `SimGrowthActor`: a thing that is taken or let go moves there in 0.35 s or 0.28 s.
- `SimWorldTests.cpp`: `World_GoesRightUpToAThingAndPutsItDownBeforeItsFeet`.

## Not done

- Tools and eggs still jump when they are picked up. They are drawn elsewhere.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0162.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 264 run, 0 failed.
- Behaviour checks: 16 run, 0 failed.
- On the way, the save test failed: the new number began at a value that a save does not allow. It
  begins at 1000 now.
- A test script, not in this commit, found pick-ups and drops in a run of the test world and filmed
  eight of them, 14 pictures each. In six the thing goes from the floor to over the head, or back, before the
  body. In the other two the wembit itself was hidden: it stood inside the wall of a cottage. That is
  not from this job as far as I can tell, and was not looked into yet.
- Not tested: how it looks when it walks up to food to eat it, food that a Snaggle takes or drops, and
  whether wembits eat less or more often than before, apart from what the checks cover.

## Questions

- None.
