# Report 0179: the hours before the first egg

## Done

- `SimWembitActor.h/.cpp`: `ShowWooing`, with the look and the happy face that go with it.
- `SimWembitAnim.h/.cpp`: a new share, `Woo`.

## Why the first young ones come at about hour 25

24 new games, 72 females, 30 hours each. Hours of play, for the first in each game:

| Step | At hour | Takes |
|---|---|---|
| The first female is grown | 17.0 | |
| She is ready to mate | 21.6 | 4.5 |
| She has mated | 21.95 | 0.4 |
| She lays the egg | 23.95 | 2.0 |
| It hatches | about 25 | 1.0 (from the rules, not measured here) |

- They find each other quickly. The long step is a rule: a young female first waits half of a mother's rest, about five
  hours when she is well fed (`ComingOfAgeShare`).
- Males are ready 56 % of the time between hours 17 and 24, females 2 %. So the males wait for them.
- If the 25 hours should be shorter, that one number is the place to change it, or the growing up itself. Nothing was changed.

## Not done

- The females do not answer the showing-off. That would be a change in the simulation or a further job.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0179.txt`.

## Tested

- All 276 tests: 0 failed.
- Greeting, live in one new game, 45 seconds with six babies and 45 seconds with six children: 2 greetings each time, none
  shorter than half a second. With so few it says only that they do not greet all the time.
- The fastest turn of a head during a greeting read 1,600 degrees a second among the babies and 27,000 among the children.
  The second is most likely an error of the measurement at a stalled picture, because the code eases the head round and
  cannot turn it that fast. It was not looked at in pictures.
- Cost of the greeting with 30 wembits: 0.009 ms in each frame. It stays as it is. The showing-off was not timed.
- In the simulation, before this change, a grown one that was ready stood near one of the other sex for more than a second
  about 12 times in an hour, 4.8 seconds on average. That is how often it can show at most.
- Filmed with the world paused: two pairs close up and one from the follow camera's distance, where it is small.
- Filmed live at hours 18, 19 and 20 of a new game: it showed all three times. A greeting ends it when she comes close.
- The 16 behaviour checks were not run, because the simulation is the same as in 0177.

## Questions

- Is about 25 hours until the first young ones right?
- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
