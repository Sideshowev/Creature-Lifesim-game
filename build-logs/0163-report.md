# Report 0163: nobody stands in a wall

## Done

- `SimWorld`: `KeepOffWalls` keeps a place away from every edge without an opening, and
  `ComeOffWalls` moves one out that got too near, for example when it was shoved. A wembit
  keeps 0.125 m (half the wall) and 0.17 m times its size away. Walking, running away, tag, the
  goals of wandering, and things that are pushed, hit or put down use it.
- `SimSnaggle.cpp`: the Snaggle's middle keeps 0.5 m away.
- `SimOpenValleyTests.cpp`: `OpenValley_NobodyWalksIntoAWall`. It fails on the code before this job.

This also holds for railings and for the outer edge of the valley.

## Not done

- One that is asleep is not moved. Things that the hand puts down, food that falls from a plant and
  eggs can still lie against a wall.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0163.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 265 run, 0 failed.
- Behaviour checks: 16 run, 0 failed.
- Measured in 36 valleys before and 36 after, 8 grown wembits, 8 hours each:

| | Before | After |
|---|---|---|
| Waking time less than 0.2 m from a wall | 2.7 % | 0.01 % |
| The Snaggle less than 0.4 m from one | 0.05 % | 0 |
| Metres walked, for three valleys | 268,244 | 279,608 |
| Bites, for three valleys | 6,901 | 6,955 |
| Steps walking on the spot, for three valleys | 2,543 | 2,502 |

  They walk about 4 % more. That is 2.7 times the spread, so it may be real. The cause was not looked into.
- Measured too, since job 0162 left it open: with 0162 and this job together wembits take as many
  bites as before both, 6,937 against 6,909 for three valleys, and are as hungry.
- A test script, not in this commit, filmed six moments when a wembit came near a cottage wall:
  it stands and walks beside the wall. Railings and the tree house were not filmed.

## Questions

- None.
