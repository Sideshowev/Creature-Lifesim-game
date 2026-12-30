# Report 0178: wembits greet each other

## Done

- `SimWembitActor.h/.cpp`: `ShowGreeting` finds out who meets whom, and the look, the mood and the idling go along.
- `SimWembitAnim.h/.cpp`: two new shares, `Greet` (ears, feelers, nods) and `Wave` (paw and tail).

## Not done

- They do not touch noses. Most meetings are in passing, and they would have to stop for it, which the simulation decides.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings,
  all C4251. The output is in `build-logs/0178.txt`.

## Tested

- All 276 tests: 0 failed.
- Measured in 12 new games of 35 hours, before the change. Pairs that had been 5 m apart and came within 1.3 m:

  | | Babies | Children | Grown |
  |---|---|---|---|
  | They stay close, on average, seconds (counted up to 10) | 5.3 | 2.7 | 4.0 |
  | Longer than 1.5 seconds | 88 % | 57 % | 71 % |
  | Both stand for a second | 47 % | 15 % | 21 % |

  So the greeting is short and works while they walk.
- Filmed live: two babies in passing, two children close up and from the follow camera's distance, a grown one with a
  baby. In the first version two that had passed each other went on waving with their backs turned. That is gone.
- Filmed close up with the world paused: two children, a grown one with a baby, two grown strangers. The last ones only
  nod. The paw was moved forward after the live films, because the head hid it. The strangers were not looked at again
  after that, as they do not wave.
- From the follow camera's distance the two are small, and the wave is hard to make out.
- Not measured: how often a greeting shows in play after the change, and what it costs with many wembits.
- The 16 behaviour checks were not run, because the simulation is the same as in 0177.

## Questions

- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
