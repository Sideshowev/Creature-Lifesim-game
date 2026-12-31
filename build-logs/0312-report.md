# Job 0312: a frightened wembit holds its hands to its chest

## Done

- `SimWembitAnim.cpp`: scared, it lays both palms on its chest, one a little higher than the other. It uses the
  same way of laying the palms on its own body as when it is hungry or hurt. The arms were bent by fixed angles
  before.

## Not done

- While it gets into the pose or out of it, a palm can be up to 4 cm from the skin for a moment.
- Two spots look bald in the pictures: the cream one's wrist and the russet one's cheek behind the ear. They
  have hair in the model. That is another job.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0312.txt`.

## Tested

- 287 tests, 0 failed.
- Distance of the palms from the skin, middle of about 20 readings, left and right hand:

  | | Before | After |
  |---|---|---|
  | Cream | 0.36, 0.18 cm | 0.27, 0.26 cm |
  | Russet | 2.39, 0.96 cm | 0.19, 0.28 cm |

  For the cream one the distance was small before too, but its hands were inside its face.
- Pictures of both bodies from several sides: the face is free, the hands rest on the chest. From some sides an
  arm or the head hides one hand. The pictures were taken before the full rebuild, with the same code.
- The hungry and the hurt pose share this code. With no fear the formulas give the same values as before. Their
  measured distances (middles of 0.4 to 1.1 cm before, 0.4 to 0.8 cm after) differ from run to run.
- The behavior checks were not run. Nothing in the simulation changed.
- The old wembit in this pose, which uses the same code: face free, hands on its body, middle distance 0.09 to
  0.57 cm. Not measured before the change.

## Questions

- None.
