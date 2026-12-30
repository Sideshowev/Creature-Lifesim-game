# Report 0143: the Snaggle raids food

## Done

- `SimWorld.h`, `SimSnaggle.cpp`: `Raiding` and `CarryingOff`, `SnaggleRaids`,
  `SnaggleTakes`, and the event `SnaggleStole`.
- `SimSaveFields.h`, `SimInspect.cpp`: the new values. An older save still has the same fields.
- `SimValleyActor.h/.cpp`: food in its mouth is drawn there. `SimSnaggleActor.cpp`: no
  purring in the middle of a raid. `SimDeveloperPages.cpp`: words for the event.
- `SimSnaggleTests.cpp`: raids only food that is guarded, not as a friend, and drops it
  when slapped.

## Not done

- It does not take food out of a wembit's hands, and does not come into a cottage.
- The player gets no message about a raid. It is only in the developer's event list.
- The wembits do not chase it or defend their food.
- It has no pose of its own for sneaking up or for carrying.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0143.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 246 run, 0 failed. One is new.
- Behaviour checks: 16 run, 0 failed.
- Measured in four valleys with 10 wembits, for 8 hours of play each: 3, 3, 5 and 10
  raids, of which 3, 3, 4 and 9 got the food. Nobody died or was struck.
- A test script, not in this commit, filmed a raid. It put the food, two wembits and a
  hungry Snaggle close together.
- Not tested: a crowd that makes it drop the food, taking the food back by hand, loading
  an old save, and a save made in the middle of a raid.

## Questions

- None.
