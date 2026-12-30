# Report 0185: wembits watch the Snaggle's ball game

## Done

- `SimWorld.h/.cpp`: `FindGameToWatch`. It only reads the world.
- `SimWembitActor.h/.cpp`: `WatchesId`, `WatchSeconds`; turning, looking and the curious face.
- `SimSnaggleTests.cpp`: `Snaggle_ItsGameCanBeWatched`.

## Not done

- No wembit stays or comes closer to watch. Many walk on after a second or two, because the simulation is unchanged.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0185.txt`.

## Tested

- All 280 tests: 0 failed. All 16 behaviour checks: 0 failed.
- Before, 12 games of 45 hours: a wembit was awake 2.5 to 7 m from the Snaggle in about 4 of 10 ball games. Of those within
  10 m about 4 of 10 faced it.
- After, the same 12 games: in 1056 of 6198 ball games (17 %) at least one wembit stands, at ease, where it can watch for two
  seconds or more. That is about 2 an hour. In half of them it is a baby or a child. This counts who can watch, not what was
  drawn.
- Six real games filmed. In four a wembit turned its head or body to the Snaggle. In one it faced it already. In the last one
  it looked only near the end, and why was not looked into.
- Judged from still pictures by the one who made it.

## Questions

- None for this job.
