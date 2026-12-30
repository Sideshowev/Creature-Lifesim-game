# Report 0157: with nothing to do

## Done

- `SimWembitActor` (`ShowIdling`): when a wembit stands about, it does one of four small
  things for one to three seconds, with a pause of 0.8 to 3.5 seconds in between. After 2.5
  to 7 seconds it sits down, an old one sooner. Which and when is chance on screen, not in
  the simulation.
- `SimWembitAnim`: the poses for washing, scratching an ear and sniffing. The stretch and
  the sitting were there already.
- One that chose to put something down with empty hands stayed bent over with its arms out
  for as long as it wanted to. It only does so now if it has just put something down.

## Not done

- Why they stand still so much is in how they decide, and was not touched.
- The Snaggle has no such movements.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0157.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 261 run, 0 failed. The simulation did not change, so the behaviour
  checks were not run.
- Before: 12 valleys with ten founders for three hours. Awake wembits had nothing to show
  for 53% of the time.
- Test scripts, not in this commit, filmed each movement from close by, and ordinary play.
  In that film they showed one of the four for 36% of the time that they stood still, and
  sat for 14% of it. When one walked off, what was left of it was gone within 0.11 seconds.
- After the close pictures the hands of a grown one were moved in a little once more for the
  washing. That last change was not looked at from close by.
- Two older questions, answered by film, with nothing to change: the dark spot at the root of
  a feeler is the shadow of its knob, and long fur on 32 wembits in view costs about 0.13 ms
  of a frame of 6.1 ms on this PC (with an RTX 5090).

## Questions

- None.
