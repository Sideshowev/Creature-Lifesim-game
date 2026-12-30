# Report 0148: wembits keep apart

## Done

- `SimWorld.h/.cpp`: `KeepApart`; parents look in on their egg, in `FollowParent`.
- `SimBreedingTests.cpp`: a new test, and 24 meadows in place of 8 in
  `Breeding_ABabyKeepsToItsMotherAndParentsToTheirEgg`.

## Not done

- Two that are both asleep or dead on one spot stay there.
- Wembits still stand inside toys and plants.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0148.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 255 run, 0 failed. One is new.
- Behaviour checks: 16 run, 0 failed.
- Measured in 5 open valleys for 4 hours each. Share of the time that a wembit is within
  0.3 m of another:

  | Founders | Before | After | Energy before, after | Eggs before, after |
  |---|---|---|---|---|
  | 10 | 0.96 % | 0.14 % | 0.843, 0.838 | 25, 25 |
  | 30 | 2.23 % | 0.27 % | 0.362, 0.369 | 64, 66 |

  Nobody starved in any of them. What is left includes babies, who may stand closer.
- With the new rule the family test failed. In 64 meadows it turned out that 8 were too few
  and luck had decided. Time near the mother, baby against stranger: 2.9 times before, 2.7
  after. Time near the egg, parents against stranger: 1.2 times before and after, which is
  less than the 1.4 that report 0142 gives. That is why parents now look in on their egg:
  1.4 times in the same 64 meadows. The limits in the test were not changed.
- A test script, not in this commit, filmed six wembits put on one spot. They ended up side
  by side.
- Not tested: two that meet in a doorway or on the ramp, on film, and how the stepping
  aside looks up close.

## Questions

- None.
