# Report 0194: every action close up, the worst first

## Done

- `SimWembitAnim.h/.cpp`: when it washes, its palms and fingers lie on its face, with the code that also holds a ball. When it scolds,
  it shakes its paw beside its head.

## The list

Filmed one at a time, on a wembit that stands still, four pictures each. The order is my own judgement.

1. Scolding: the fist was at its own mouth and looked like thinking. Mended.
2. Washing: the hands waved in the air beside the cheeks. Mended.
3. Pushing a plant: the arms still go to fixed angles, up to 16 cm from it (measured in 0192 and 0193).
4. Hungry: the hands should rub the belly, and hang beside it.
5. Hurt: the hand should lie on the side that hurts. Not looked at from close enough.
6. Scratching an ear: the hand goes behind the head, where nobody sees it.
7. Hugging: filmed without the other one, so the hands could not be judged.

Sitting, curling up and sleepiness were not shown properly by this way of filming, and need a film of their own.

## Not done

- 3 to 7 of the list.
- The gap between the palms and the face was not measured, only looked at. The face was taken as a round shape that fits the model to
  0.16 cm in the middle of all points.
- The paw that is shaken is a loose fist: the fingers are bent, not shut.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0194.txt`.

## Tested

- All 281 tests: 0 failed. The behaviour checks were not run again: the simulation did not change since 0192.
- Holding and eating, measured again: 0 % of the frames failed, for both palms and all fingers.

## Questions

- None.
