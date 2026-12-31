# Job 0319: a sleeping wembit lies on the ground

## Done

- `SimWembitAnim.h`, `SimWembitAnim.cpp`: three new numbers for each build: `LiesLower`, `HeadRests` and `TailCurls`.
  The right ear, which it lies on, folds back along the ground.
- `SimWembitActor.cpp`: the lying height takes `LiesLower` off.

The old body lies a little lower too, and its right ear folds as well.

## Not done

- One young russet sleeper still had its lowest ear part 6.7 cm (at size 1) under the ground, against 1.6 to 3.9 for
  the others. The cause was not looked for.
- An awake wembit can stand so close to a sleeper that they overlap. That is where the simulation puts them.
- This job began as a look at turning on the spot, where the new bodies seemed to squat. That came from the filming:
  taking a picture halts the game for a moment. Without pictures the hips stay up, so nothing was changed there.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0319.txt`.

## Tested

- 287 tests, 0 failed.
- Lowest skin above the ground in centimetres at size 1, on flat ground. Below 0 is pressed in, which the fur hides.
  The ears of the first films, before the ear was folded, went 5 to 10 cm in.

  | body | trunk | head | ears | tail end (bone) |
  |---|---|---|---|---|
  | cream | -1.1 to -1.6 | -0.1 to -2.3 | -0.7 to -3.1 | 3.8 to 5.2 |
  | russet | -0.7 to -1.8 | -0.7 to -1.1 | -1.6 to -6.7 | -1.6 to -2.7 |
  | old | -1.2 to -1.4 | -1.0 to -1.4 | -1.8 to -2.5 | not measured |

- Pictures of the cream and the old body asleep in a bed, and of both new bodies asleep on the grass at night.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
