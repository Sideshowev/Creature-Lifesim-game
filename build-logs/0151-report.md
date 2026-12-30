# Report 0151: the Snaggle goes round things

## Done

- `SimSnaggle.cpp`, `SimWorld.h`: `SnaggleKeepsOut`. Going round sleepers and the dead (job
  0147) moved there from `SnaggleShoves`, which now only shoves those that are awake.
- `SimSnaggleTests.cpp`: two new tests. It goes round a plant and eats fruit before, in and
  behind it. It gets past a plant that somebody lies under, for twelve places to lie.

## Not done

- It still runs through things while it charges.
- More than 24 things within 3.5 m of it are not all looked at.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0151.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 259 run, 0 failed. Two are new.
- Behaviour checks: 16 run, 0 failed.
- Measured in 64 open valleys with 8 wembits, 8 hours each:

  | | Before | After |
  |---|---|---|
  | Walking within 0.35 m and 0.8 of the radius of a plant, toy or machine | 1.6 % | 0.01 % |
  | Stood still for 10 s while it walked | 0 times | 0 times |
  | Bites eaten | 9839 | 9819 |
  | Raids that got the food | 420 | 343 |
  | Wembits struck | 670 | 647 |
  | Wembits killed | 0 | 0 |

- **It raids less, by about a sixth.** In 48 of the valleys I counted how raids go: it began
  332 before and 277 after, and got the food in 95 % and 94 %. So it does not fail more often,
  it begins fewer. I did not find out why, and left it.
- The first version chose a side for each thing by itself. It got stuck 24 times in 16
  valleys, once for more than three minutes, mostly between a plant and somebody asleep under
  it. That is why it goes round groups.
- A test script, not in this commit, filmed it on its way between a tree and a sleeper. It
  went round behind the tree.
- Not tested: machines and gadgets by themselves.

## Questions

- None.
