# Report 0182: children keep old wembits company

## Done

- `SimWorld.h/.cpp`: `FindCompany`, used in `Wander`.
- `SimWembitActor.cpp`: the look and the happy face of a baby beside its mother, for these two as well.
- `SimBreedingTests.cpp`: test `Breeding_AChildVisitsAnOldOne`.

## Not done

- The child does not choose its own grandparent first. It goes to the nearest old one.
- They stand face to face, not side by side.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0182.txt`.

## Tested

- All 278 tests: 0 failed. One of them is new. My first two versions of it failed: in an empty meadow a child and a grown
  one stand close to each other far more often than a child and an old one, for a reason I did not look into. The test now
  compares visiting time with the time between: together 15 % against 9 %.
- The 16 behaviour checks: 0 failed.
- 12 new games of 85 hours, before and after, day and night, from hour 62 on:

  | | Before | After |
  |---|---|---|
  | An old one stands with a child | 0.2 % | 1.8 % |
  | A child stands with an old one | 0.4 % | 4.1 % |
  | Old ones hungry | 24 % | 23 % |
  | Children hungry | 12 % | 10 % |
  | Children playing tag | 5.0 % | 4.8 % |
  | Births | 208 | 206 |
  | Mean life of the first six, hours | 79.1 | 79.1 |
  | Killed by a Snaggle, all ages | 5 | 7 |
  | Starved | 2 | 2 |

  Five against seven is too few to say whether that is chance.
- Filmed live, three visits by day, with three old ones added to a new game at hour 8. In the first the child and the old
  one look at each other and the child sits down. In the other two the old one turned to somebody else for part of it.
- Not filmed in a game that reached hour 62 by itself.

## Questions

- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
