# Report 0158: a Snaggle with nothing to do

## Done

- `SimSnaggleActor` (`ShowIdling`): while the Snaggle rests it does one of five small things
  for one to three and a half seconds, with a pause of 1 to 4.5 seconds in between. It is
  mostly sniffing, as it is a wary animal. Which and when is chance on screen, not in the
  simulation.
- `SimSnaggleAnim`: the poses for sniffing the air, sniffing the ground, scratching with a
  hind foot, and stretching. The shake of its coat was there already.

## Not done

- No yawn: the model has no bone for its jaw.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0158.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 261 run, 0 failed. The simulation did not change, so the behaviour
  checks were not run.
- Before: 12 valleys with ten founders for four hours. The Snaggle rested on its feet for 28%
  of all the time, and slept for another 28%.
- A test script, not in this commit, filmed each movement from close by, set by hand, and
  then the Snaggle left to choose for itself for about 15 seconds. It chose sniffing the
  ground and scratching in those films.
- Not filmed: how a movement ends when it starts to warn somebody or walks off. By the code
  it fades within about a quarter of a second.
- Left over from 0157: a grown wembit washing its face, from close by. The hands are at its
  cheeks and do not go into its head.

## Questions

- None.
