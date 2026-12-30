# Report 0180: old wembits look old

## Done

- `SimWembitActor.cpp`: silver coat in place of the paler one of 0130, and half-lowered lids.
- `SimWembitAnim.cpp`: stoop, hanging ears and feelers, waddle and nod.

## Not done

- A paw held to its back while it walks. It was built and filmed, but the arm is too short to reach and only hung down, so
  it was taken out again.
- Nothing new happens between old ones and the young. Old ones stand near a standing young one 0.3 % of the day, in spells
  of about four seconds. A child that keeps an old one company needs a change in the simulation.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0180.txt`.

## Tested

- All 276 tests: 0 failed.
- Measured in 12 new games, hours 40 to 85, by day:

  | | Grown | Old |
  |---|---|---|
  | Asleep | 36 % | 46 % |
  | Walking | 38 % | 43 % |
  | Standing | 22 % | 9 % |
  | Hungry is what it feels most | 9 % | 21 % |
  | Metres in a second | 0.47 | 0.36 |
  | Energy | 0.80 | 0.56 |

  So old age is not restful: they are hungrier and on their feet for longer than grown ones. The cause was not looked into.
- Filmed with the world paused, one grown and two old ones (a light and a brown coat): standing, sitting, walking from both
  sides, and from the follow camera's distance. The silver coat, the stoop and the ears show close up. From afar only the
  darker coat shows.
- The last film was before the paw was taken out. After that only the build and the tests were run.
- Not filmed live, and not with very dark coats.
- The 16 behaviour checks were not run, because the simulation is the same as in 0177.

## Questions

- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
