# Report 0160: stolen food stays in its mouth

## Done

- `SimSnaggleActor.cpp` tells `SimValleyActor` which way each model faces, and
  `SimGrowthActor.cpp` draws the food that is carried off at that mouth. In the world the
  Snaggle turns at once, and its model takes up to about a second.
- `SimGameMode.cpp`: the food is drawn after the Snaggle in each frame.

## Raids since job 0151: nothing is wrong

Report 0151 said that the Snaggle raids about a sixth less since it goes round things. That was
chance. In fresh valleys, 60 for each, 8 wembits, 8 hours:

| | Without | With |
|---|---|---|
| The code just before and just after 0151, raids for each valley | 6.30 ± 0.28 | 6.38 ± 0.28 |
| Today's code, going round things off and on | 6.17 ± 0.36 | 6.45 ± 0.38 |

Bites, meals and wembits struck are about the same as well. Nothing was changed.

## Not done

- Nothing in the simulation changed.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0160.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 263 run, 0 failed. The simulation did not change, so the behaviour
  checks were not run.
- A test script, not in this commit, filmed a raid: it runs in, takes the fruit from between three
  wembits, turns round with it and runs off. Before, the fruit hung in the air beside it in the turn.
  Now it is at its mouth in all seven pictures from the moment it has it.
- Filmed too, with nothing to mend: the Snaggle breaks off a scratch to warn a wembit (the foot
  is down within about a tenth of a second), and a grown one, a child and a baby side by side.
- Not tested: a stolen bun. It is drawn by the same lines as the fruit.

## Questions

- None.
