# Report 0128: a wembit that moves like it is alive

## Done

- `SimWembitAnim.h/.cpp`: walk, scamper, looking, lagging ears, feelers and tail, and
  the tumble, all worked out in code on top of the standing moods. The model's own
  walk animation is no longer used.
- `SimWembitActor.h/.cpp`: sets these each frame from the wembit's speed, turning,
  what it has its mind on, and hits by a Snaggle. The model turns smoothly.

## Not done

- No new faces, and the hands do not hold things.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0128.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 240 run, 0 failed. Nothing in the simulation changed.
- A test script, not in this commit, played the game and took pictures of wembits
  running, standing, looking at a toy, and being hit by a Snaggle.
- Feet, scampering at about 0.6 metres a second: over 30 steps the body went about
  70 mm while a foot was down. The foot typically slipped 3 mm. One step slipped
  47 mm. It is most likely a wembit coming into view, because Unreal does not move
  the bones of one that is off screen. That was not checked.
- Six more steps showed no foot movement at all. They were left out of the figures
  as wembits off screen.
- The first version let a foot float in front and sink behind, by up to 1 cm. The
  ankle stands a little ahead of the hip, and that was not counted. It is now.
- 4.0 ms a frame.
- Not tested: the movement seen in motion, since only pictures were seen; the slip at
  a slow walk; a wembit in the hand, whose legs may run while it is carried; slopes
  and ramps.

## Questions

- None.
