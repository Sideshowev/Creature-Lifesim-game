# Report 0193: fingers that close on things

## Done

- `SK_Wembit.uasset`, `SK_Wembit_Skeleton.uasset`: 16 new bones, `thumb`, `index`, `middle` and `ring`, `_01` and `_02`, left and
  right. The skin that followed the hand bone is shared out between it and them. Made with Unreal's own skeleton and skin weight tools.
- `SimWembitAnim.cpp`: the fingers close on what the hands are on. The fist for scolding.

## What was measured

The model before and after: no old bone and no point of the hands' skin moved at rest (0.0 cm). 34 bones before, 50 now.

The gap between the thing and the nearest skin of each finger, in every frame of holding: about 3,700 frames for each kind of thing.
Middle value over the frames, in cm. Below 0 is pressed in. A frame fails when it is off by more than 0.5 cm.

| | thumb | index | middle | ring | failed |
|---|---|---|---|---|---|
| grown, fruit (left / right) | 0.0 / -0.2 | 0.0 / 0.0 | 0.0 / -0.3 | 0.1 / -0.1 | 0 % |
| grown, bun | 0.0 / -0.2 | 0.3 / 0.0 | 0.0 / -0.3 | 0.1 / -0.1 | 0 % |
| grown, ball | 0.0 / -0.2 | 0.1 / 0.0 | 0.0 / -0.3 | 0.1 / -0.1 | 0 % |
| grown, egg | 0.0 / -0.2 | 0.1 / 0.0 | 0.0 / -0.3 | 0.1 / -0.1 | 0 % |
| child and baby, fruit and ball | 0.0 / -0.1 | 0.0 / 0.0 | 0.0 / -0.3 | 0.1 / -0.1 | 0 % |
| eating, grown and child | 0.0 / -0.2 | 0.1 / 0.0 | 0.0 / -0.3 | 0.1 / -0.1 | 0 % |

The palms, measured again: holding 0 % failed, lowering 0 %. Lifting: one frame each for the fruit (1.4 cm) and the egg (0.9 cm).
Pushing, pulling and hitting a ball or a fruit: 0 % failed.

## Not done

- The gap of the fingers was measured while holding and eating, not while pushing, pulling, hitting, lifting and putting down.
- In the filmed blow of a grown wembit on another, the palm was 0.8 cm off the fur. In the last frame in which a grown one lets go of
  a ball or an egg, its palm was up to 2.6 cm off.
- The fist has not been filmed.
- The hands do nothing new when they hold nothing: they rest as they did.
- The speed of the game with many wembits was not measured.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0193.txt`.

## Tested

- All 281 tests: 0 failed. The behaviour checks were not run again: the simulation did not change since 0192.
- The cleaned model files were loaded and filmed in the game.

## Questions

- None.
