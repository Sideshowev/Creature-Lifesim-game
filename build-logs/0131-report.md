# Report 0131: what a wembit does can be seen

## Done

- `SimWembitAnim.h/.cpp`: the movements for each act.
- `SimWembitActor.h/.cpp`: works out the act from what the wembit does and touches,
  moves the mouth, and adds the curious mood.
- `SimValleyActor.h/.cpp`: `CarriedHeight`, how high a carried thing is drawn.
- `SimGrowthActor.cpp`, which is GSERVER's: one line uses `CarriedHeight`.

## Not done

- A wembit can eat or push a thing from up to 0.6 metres away, so its hands often do
  not touch it. The simulation decides that distance. Not changed.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0131.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 241 run, 0 failed. Nothing in the simulation changed.
- A test script, not in this commit, waited for wembits to do each act by themselves,
  froze the world and took pictures: eating, pushing, pulling, picking up, hitting,
  talking and carrying a ball.
- Catching its breath and meeting something new did not come up in the time given.
  The script set those two by hand.
- 3.8 ms a frame.
- Not tested: the acts seen in motion; a wembit that carries an egg or fruit; a
  carrier that is still growing on screen, where the thing may float a little.

## Questions

- None.
