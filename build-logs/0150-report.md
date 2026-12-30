# Report 0150: wembits do not stand inside things

## Done

- `SimWorld.h/.cpp`: `KeepOutOfThings`.
- `SimBreedingTests.cpp`: a new test. It steps out of a plant or toy, goes round a plant on
  the way to its parent, and eats fruit in the middle of a plant.
- Two older tests depended on chance and were changed:
  - `Breeding_TheEggIsLaidWhereSheStandsAndHatches`: in the new run a parent carried the egg
    as it hatched. The baby may then be 0.1 m from where the egg was a step before. For an
    egg that lies there it is 0.01 m, as before.
  - `OpenValley_AWembitWalksUpToTheTreeHouseAndDownAgain`: it looked at one valley, and gets
    up to three now. See the numbers below.

## Not done

- One that falls asleep beside a thing is not moved.
- The Snaggle still walks through things.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0150.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 257 run, 0 failed. One is new.
- Behaviour checks: 16 run, 0 failed. Punishment passed this time; report 0149 says why it
  fails now and then.
- Measured in 5 open valleys for 4 hours each. Share of the time that an awake wembit is
  within 0.8 of the radius of a plant, toy, machine or egg:

  | Founders | Before | After | Energy before, after | Eggs before, after |
  |---|---|---|---|---|
  | 10 | 1.01 % | 0.06 % | 0.836, 0.845 | 25, 24 |
  | 30 | 0.67 % | 0.04 % | 0.367, 0.363 | 67, 65 |

  Nobody starved in any of them.
- Measured in 24 open valleys with 4 wembits for 12 hours: the tree house was visited in 23
  valleys before and in 24 after, 103 and 93 times.
- A test script, not in this commit, filmed one that was put in a tree trunk. It stepped
  out and walked off.
- Not tested: going round a thing on film, and machines and gadgets by themselves.

## Questions

- None.
