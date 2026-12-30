# Report 0177: children look for each other

## Done

- `SimWorld.h/.cpp`: `FindFriend`, and a child goes to a friend for half of its walks.
- `SimBreedingTests.cpp`: a new test, `Breeding_AChildLooksForAFriend`. `Breeding_NobodyPlaysTagOnANarrowRamp` now runs in
  five worlds. It failed with this change. In 240 small worlds two children came to a game in 214 before the change and
  in 218 with it, so a single world fails about one time in ten by luck.

## Not done

- Babies feel hurt a little more often since 0176. In the code, pain among them comes from hitting each other. It is
  about 2 % of the time and does no harm that was seen, so it stays.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings,
  all C4251. The output is in `build-logs/0177.txt`.

## Tested

- All 276 tests: 0 failed. All 16 behaviour checks: 0 failed. "Individuals" failed with a first version, which drew a
  random number for a child even when it was alone in the world. That check is sensitive to luck. It passes now that
  the friend is looked for first.
- 24 new games with the six first eggs, 35 hours each, the same seeds before and after. Children, hour 5 to 17:

  | Share of the time | Before | After |
  |---|---|---|
  | Nobody within 8 m | 46 % | 32 % |
  | Another young one within 2 m | 14 % | 21 % |
  | Playing tag | 4.4 % | 6.2 % |
  | Bored | 2.9 % | 3.9 % |
  | Hungry | 0.4 % | 0.4 % |

  Bites eaten per run did not change. None of the 144 first wembits died in their first 30 hours, before or after.
- Every one of these worlds had a next generation: the first egg after 24 hours on average, the first young one an hour
  later, and about 9 living at hour 35.
- Filmed live by day, out of doors, with the first version of the rule: five babies about in a group at hour 2, and
  three children that meet and part at hour 8.
- Not tested: a world that was saved before this change.

## Questions

- The player waits about 25 hours of play for the first young one of the next generation. Is that what you want?
- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
