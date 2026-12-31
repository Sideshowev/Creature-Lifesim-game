# Job 0322: the cream face in one color

## Done

- `MI_Cream_Skin`: tint from 0.90/0.90/0.90 to 0.84/0.90/1.20.
- `MI_Cream_Blink`, `MI_Cream_Lid`: the same way cooler.

## Not done

- Seen at 3840x2160 and left for the next time the model is saved, because its file is 75 MB: the antenna balls have
  corners and are not green to the bottom, and a clump of fur shows inside the ear.
- The edge between sun and shade on the fur is hard. A softer sun would mend that; the sun belongs to GSERVER.
  Numbers that worked in a test: `light_source_angle` 5 and `r.Shadow.Virtual.SMRT.MaxRayAngleFromLight` 0.12.

## Build

Not built: no code changed.

## Tested

- Pictures at 3840x2160 in daylight before and after. The yellow spots are gone. Not looked at by lamplight or at night.
- The tests were not run: no code changed.
- Card time for 24 new wembits. Earlier reports gave it at 1280x720 only.

  | size | at 2 m | at 4 m | at 6 m | at 10 m |
  |---|---|---|---|---|
  | 1280x720 | 9.1 | 6.1 | 5.2 | 4.7 |
  | 2560x1440 | 11.8 | 7.3 | 5.8 | 5.2 |
  | 3840x2160 | 14.7 | 8.7 | 6.9 | 5.8 |

- The changed files were searched for the user name and folders of this PC: none.

## Questions

- None.
