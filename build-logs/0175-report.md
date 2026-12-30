# Report 0175: the moods hold in live play

## Done

- `SimWembitActor.cpp`: a mood shows after half a second of standing, and a hungry or bored wembit waits longer between
  its small acts.

## Correction to 0174

- That report said the flicker was gone, going by the three seconds for which a mood is held. Measured on screen, short
  spells were still there. The mood no longer flickered, but walking off and the small acts ended the pose as well.

## Not done

- Very short spells are not gone: fewer for boredom, about as many for hunger. In 19 of the 22 left, the wembit walked
  off or started to do something, and then the pose has to go. What ended the other 3 is not known.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings,
  all C4251. The output is in `build-logs/0175.txt`.

## Tested

- All 274 tests: 0 failed.
- Measured in live play by day, eight grown wembits for about a minute, three kept hungry and five kept bored by the
  script. One run before and one after, so small differences may be chance:

  | | Hungry before | Hungry after | Bored before | Bored after |
  |---|---|---|---|---|
  | Spells | 32 | 34 | 56 | 34 |
  | Shorter than a second | 10 | 11 | 16 | 11 |
  | Middle length, seconds | 1.6 | 2.6 | 1.4 | 1.7 |
  | Share of the time shown | 26 % | 48 % | 25 % | 23 % |

- Filmed live, close up: a grown hungry wembit rubs its belly and bends over. The paws are at the front of
  the belly, towards its sides.
- Not measured: sleepy and hurt wembits, which wait the same half second.
- The 16 behaviour checks were not run, because the simulation is the same as in 0168.

## Questions

- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
