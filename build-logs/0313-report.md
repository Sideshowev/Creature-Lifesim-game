# Job 0313: a hurt wembit's hand lies on its side, not in it

## Done

- `SimWembitAnim.h`: `SideRound`, how much wider the body is at its left side: 5.2 cm for the old body, 2.2 for the
  russet and 4.2 for the cream one.
- `SimWembitAnim.cpp`: in the hurt pose the left hand uses it. The right hand comes 0.4 cm closer.

## Not done

- The right hand of the old body is still 0.4 cm inside on one wembit and 0.9 cm on the other.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0313.txt`.

## Tested

- 287 tests, 0 failed.
- Distance of the palms from the skin in the hurt pose at full strength, middle of about 20 readings, left and right
  hand:

  | | Before | After |
  |---|---|---|
  | Cream | 1.22, 0.63 cm | 0.23, 0.52 cm |
  | Russet | 0.63, 0.56 cm | 0.44, 0.29 cm |
  | Old body, two wembits | not measured | 0.35, 0.42 and 0.48, 0.91 cm |

  With a value of 3.2 the left hand of the old body was 1.3 and 1.4 cm away, so before it was at least about as
  far. The new bodies were measured on the full rebuild, the old one just before it with the same code.
- The hungry and the frightened pose do not use the new value. They measured 0.3 to 0.75 cm in this run. The
  frightened russet one had 0.35 and 0.46 cm in the run for 0312 and 0.63 and 0.75 cm in this one, with the same
  code: the readings differ that much from run to run.
- Pictures of all three bodies from four sides.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None. A note on older reports: the distances of poses on the own body in 0304 were taken with the pose at about
  three quarters of its strength, so they are not exact. At full strength some hands are 1.3 to 1.9 cm off when
  it washes its face or scratches its ear. That is the next job.
