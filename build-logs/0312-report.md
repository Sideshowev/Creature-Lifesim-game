# Job 0312: a frightened wembit holds its hands to its chest

## Done

- `SimWembitAnim.cpp`: scared, it lays both palms on its chest, one a little higher than the other. It uses the
  same way of laying the palms on its own body as when it is hungry or hurt. The arms were bent by fixed angles
  before.

## Not done

- Two spots look bald in the pictures: the cream one's wrist and the russet one's cheek behind the ear. They
  have hair in the model. That is another job.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0312.txt`.

## Tested

- 287 tests, 0 failed.
- Distance of the palms from the skin with the pose at full strength, middle of about 20 readings, left and right
  hand:

  | | Before | After |
  |---|---|---|
  | Cream | 0.26, 0.31 cm | 0.27, 0.42 cm |
  | Russet | 1.50, 0.78 cm | 0.35, 0.46 cm |

  The largest single reading is now 0.67 cm, before it was 2.27 cm. For the cream one the distance was small
  before too, but its hands were inside its face.
- Correction: the first version of this report gave other numbers, and said that a palm can be 4 cm off for a
  moment. Both came from the test. The game eased the pose that the test had set back down, so it was measured at
  about three quarters of its strength, and at next to none after a slow frame. The code did not change.
- Pictures of both bodies from several sides: the face is free, the hands rest on the chest. From some sides an
  arm or the head hides one hand. The pictures were taken before the full rebuild, with the same code.
- The hungry and the hurt pose share this code. With no fear the formulas give the same values as before. In the
  hurt pose the left hand of the cream one is 1.2 cm inside its side, as it was before (1.1 cm).
- The behavior checks were not run. Nothing in the simulation changed.
- The old wembit in this pose, which uses the same code: face free, hands on its body, middle distance 0.09 to
  0.57 cm, measured in the weaker way named above. Not measured before the change.

## Questions

- None.
