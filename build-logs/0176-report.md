# Report 0176: the first wembits keep together

## Done

- `SimWorld.h/.cpp`: `FindWhomToFollow`. A baby without a living parent goes along with the next older one like it.
- `SimBreedingTests.cpp`: one test, `Breeding_BabiesWithoutParentsKeepTogether`.

## Not done

- Children and grown ones do not keep together in this way.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings,
  all C4251. The output is in `build-logs/0176.txt`.

## Tested

- All 275 tests: 0 failed. All 16 behaviour checks: 0 failed.
- Babies that hatch to living parents, before the change: 58 followed for an hour in 16 valleys, none died. They are
  within 2 m of a grown one for about 43 % of the time.
- A new game, 16 valleys with five first eggs each, 4.5 hours, the same seeds before and after. The game itself lays
  six eggs, so its numbers will differ a little.

  | Share of the time, after the first hour | Before | After |
  |---|---|---|
  | Nobody within 8 m | 51 % | 8 % |
  | Another young one within 2 m | 15 % | 64 % |
  | Playing tag | 3 % | 9 % |
  | Bored | 13 % | 3 % |
  | Hungry | 5 % | 1 % |
  | Hurt | 0.1 % | 1.8 % |

  Bites eaten: 9095 before, 9049 after. Deaths: none, before and after. They feel hurt a little more often. The likely
  cause is that they hit each other more now that they are close (hitting went from 0.3 % to 0.8 %), but this was not
  looked into.
- Filmed live, close up, before the change: babies that walk, wait at tag, stand about hungry, hug a fruit, fall asleep.
  They look right at their size. The bored one was hidden behind a plant.
- Filmed live after it: the six of a new game, 15 minutes in, for half a minute. They stay within a few metres of each
  other in the first cottage. They were not filmed out of doors.
- Not tested: a world that was saved before this change.

## Questions

- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
