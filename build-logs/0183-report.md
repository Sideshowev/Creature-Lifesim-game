# Report 0183: the Snaggle plays with a ball

## Done

- `SimWorld.h`, `SimSnaggle.cpp`: state `Playing`, `FindBall`, `SnaggleBats`.
- `SimSaveFields.h`: the new state may be saved. No field was added.
- `SimSnaggleActor.h/.cpp`, `SimSnaggleAnim.h/.cpp`: the crouch, the wiggle and the lunge. It looks at the ball.
- `SimSnaggleTests.cpp`: test `Snaggle_PlaysWithABallThatNobodyIsAt`.

## Its day before this

6 new games of 30 hours. By day it slept 39 %, strolled about 34 % and stood 24 %. At night it slept 23 %, strolled 41 % and
stood 31 %. It stood for about 10 seconds at a time, and does the small things of 0158 then. So more of those were not needed.

## Not done

- It does not take a ball to its den, and does not play with fruit or sticks.
- The paw hardly shows, because its legs are short. What one sees is the lunge.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0183.txt`.

## Tested

- All 279 tests: 0 failed. One of them is new.
- The 16 behaviour checks: 0 failed.
- 12 new games of 30 hours, before and after: about 11 games with a ball in an hour, 4 % of the day. Warnings 356 to 326 in a
  game, charges 8.3 to 6.8. This was measured before the last fix below. After it, 5 games gave 333 warnings and 6.8 charges.
- 12 new games of 85 hours, the finished code against 0182: births 206 to 213, mean life of the first six 79.1 to 79.5 hours,
  killed by a Snaggle 7 to 8, starved 2 to 2.
- Filmed live, three real games by day. Two faults showed in earlier films and were put right: at a wall the ball rolled
  back into the Snaggle, and with the ball just over the border of the next meadow it walked onto it. The ball is now under
  it in 0.05 % of the time it plays.
- Not filmed: a game that ends in a warning because a wembit comes for the ball. Not tested: a world saved before this change.
  A world saved while it plays does not load in an older build.

## Questions

- Is 11 short games an hour right? One number, `PlayChance`, sets it.
- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
