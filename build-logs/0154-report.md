# Report 0154: no walking on the spot

## Done

- `SimWorld.cpp`, four causes of the same fault, a wembit that changes its mind at every step:
  - One that ran from two others, one on either side, turned round twenty times a second and
    got away from neither. It now keeps to the one it runs from, unless another (more than
    0.3 m from there) is at less than 0.6 of the distance.
  - One that wandered got wedged between a thing and somebody who stood still. It now gives
    up that way and picks another (`IsWedged`).
  - A mother that waited for a baby 2.5 m behind went on and stopped by turns. Once she waits
    she does so until it is within 1.4 m, or more than 9.5 m away.
  - A baby that was soothed turned back for the first bit of pain. Once it has turned away it
    takes a little more (0.14 and not 0.08).
- `SimBreedingTests.cpp`: a new test with three crowded valleys. Nobody turns round at every
  step for two seconds. In the old code one did so for 405 steps, about 20 seconds. Now the
  longest is 18 steps, 0.9 seconds.

## Not done

- About a third of the walking on the spot is left, for the most part one held up by a thing
  or a sleeper.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0154.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 261 run, 0 failed.
- Behaviour checks: 16 run, **1 failed: Punishment**. It has failed since brief 0152, because
  too few pairs give a reading. It was not looked into again here.
- 28 crowded valleys before and after. Walking on the spot: 365 times before, 116 after.
  Starved: 160 and 163. Eggs: 429 and 413. Bites: 84,165 and 83,765. The last three are
  differences that chance can make.
- A test script, not in this commit, filmed three wembits put close together. They stood,
  and walked off without turning to and fro. The fault itself was not filmed, before or after.
- In that film they stood a little above the ground. That comes from the script: whoever is
  added to a running world is drawn in an eggshell for nine seconds. In the game only
  hatchlings are added so, and they have a shell.

## Questions

- None.
