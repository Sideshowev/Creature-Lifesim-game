# Report 0132: lighter wembits far away

## Done

- `Tools/wembit_far.py`: makes the two lighter versions. It was run on this PC's copy
  of the model. 167,955 points in the full model, 53,972 in the second version and
  14,265 in the third.

## Not done

- The lighter versions do not have the shapes for the mouth and the brows. The eyelids
  still move. From about 5 metres away a mood shows in the body, not in the mouth.
- A PC without the model sees no difference, because it shows the plain shapes.

## Build

No game code changed, so there was no clean rebuild for this job and there is no
`0132.txt`. The normal build for the test runs passed.

## Tested

- Simulation tests: 241 run, 0 failed.
- A test script, not in this commit, put 40 more wembits in the valley, 46 in all, and
  froze the world. One run each, on a very fast graphics card:

  | Camera | 6 wembits | 46 before | 46 after |
  |---|---|---|---|
  | 5 m away | 3.8 to 3.9 ms | 5.9 ms | 4.1 ms |
  | 15 m away | not measured | 5.3 ms | 3.7 ms |
  | 40 m away | 3.6 ms | 4.8 ms | 4.0 ms |

  Single runs differ by a few tenths of a millisecond.
- Pictures of all three versions from 3 metres look nearly the same.
- Not tested: the change from one version to the next in motion; a weaker PC; the
  frame time with 46 wembits that walk and think.

## Questions

- None.
