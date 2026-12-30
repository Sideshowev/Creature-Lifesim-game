# Report 0188: to bed

## Done

- `SimWorld.h/.cpp`: `FindSleepPlace`. A tired one goes to a bed, or at night to another sleeper.
- `SimCreature.cpp`: one that dozes off while it rests also goes to its place first.
- `SimWembitActor.h/.cpp`: the step aside of 0187 stays away from walls, doorways and drops. That is by the size of the
  area; no wembit in a wall was filmed before or after.
- `SimSnaggleTests.cpp`: test `World_ATiredOneGoesToABedToSleep`.

## What was measured

- 12 games of 85 hours each, before and after. Of all sleep, about 1 % was in a bed before and about 30 % after. Beside
  another sleeper: 8 % before, 20 % after. Indoors at night: 19 % before, 31 % after.
- Births, deaths, hunger and the share of life asleep stayed about the same (births 17.3 a game before, 17.0 after).
- These games were measured before the last change, which only turns the sleeper to face the middle of the bed.

## Not done

- Two that share a bed can still have a head or a tail over the rim. A try to mend it made no difference to be seen.
- About 70 % of sleep is still outside a bed: there are six beds for about 15 wembits, and many are too far off.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0188.txt`.

## Tested

- All 281 tests: 0 failed.
- The 16 behaviour checks: 0 failed at the end. In an earlier version of this job the check "Individuals" failed with the
  usual seed. It rests on luck: over 12 other seeds the code of 0187 passed 10 times and the new code 12 times.
- Filmed live: three walks to a bed and falling asleep in it, and four beds with two or three in them.
- Judged from still pictures by the one who made it.

## Questions

- None for this job.
