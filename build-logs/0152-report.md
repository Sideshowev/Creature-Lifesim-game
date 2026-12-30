# Report 0152: one that has arrived does not count as walking

## Done

- `SimWorld.cpp`, `WalkStraight`: 1e-6 m short of the goal is there. A wembit beside a
  friend or its child stood still, but was marked as walking at every step, and paid for it.
- `SimBreedingTests.cpp`: a new test. It fails without the change.

## Not done

- A rule that a hungry mother does not wait. I built it and took it out again: with the
  change above it made no clear difference (last row below).

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0152.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 260 run, 0 failed. One is new.
- Behaviour checks: 16 run, **1 failed: Punishment.** This change makes it fail always, and not by
  luck as before. In 13 full runs with other seeds it passed 4 times before and never after.
  - Slapping still teaches. Of the pairs that gave a reading, 69 of 69 were right before and
    44 of 44 after. In the one run that I read in full, all 12 came to avoid the hand.
  - The check needs 6 of 12 pairs whose unslapped twin pushes the toy in 2 % of its
    decisions. The mean is much the same (2.3 % before, 2.7 % after), but it is less even
    (median 1.6 % and 1.1 %), so 2 to 5 pairs give a reading and not 5 or 6.
- Measured in crowded open valleys (36 grown wembits and 6 eggs each, 6 hours), 96 for each
  row. Food runs short there.

  | | Starved, of about 5,490 | Mothers among them | Walked on the spot for 10 s |
  |---|---|---|---|
  | Before, mothers wait | 600 | 94 | 42,390 times |
  | Before, nobody waits | 570 | 61 | 42,059 times |
  | After, mothers wait | 593 | 65 | 1,382 times |
  | After, nobody waits | 570 | 62 | 1,479 times |
  | After, hungry mothers do not wait | 558 | 60 | 1,421 times |

  "Mothers" are the female half of the 36 it begins with. So waiting did cost mothers their lives, but
  through this fault: they paid for walking while they stood with their babies. The number
  of all that starve hardly changes, because the food decides that.
- Where there is enough food (12 grown wembits and 6 eggs, 2 valleys, 6 hours) the mean
  energy was 0.64 before and 0.74 after. That is only 2 valleys.
- The game ran with it for a short film of two wembits. They walked apart, so the film does
  not show the change.
- Not looked into: the 1,382 that are left. In the 2 valleys they were 17, most of them
  babies.

## Questions

- For GSERVER, whose check it is: Punishment needs more pairs, or a toy that wembits like
  better, so that enough of them give a reading. I left it failing and did not touch it.
