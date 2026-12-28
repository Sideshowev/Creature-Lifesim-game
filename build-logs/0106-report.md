# Brief 0106 Report

Written by the reviewer (Claude), who also wrote the brief and ran everything below.

## Done

- `SimSkyActor.h`: by the reviewer.
- `SimSkyActor.cpp`: by the local model from the reviewer's work sheet, which gave much of the code. It built at the first try. The reviewer then changed the moon, after looking at the first pictures.
- `SimGameMode.cpp`: starts the sky in place of its own two lights. By the reviewer.

No module, asset or setting was changed.

## Changed after the first pictures

At first the moon stood exactly opposite the sun. Just after sunset both were too low, and the valley was darker than at midnight. The night sky was black. Now the moon is well up at dusk and also lights the sky. The brief was changed to say so.

## Not done

- Nothing in the brief was skipped.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0106.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.**

- `run-tests.ps1`: 221 run, 0 failed.
- **Pictures:** `build-logs/0106.png`. From the top left: just after sunrise, noon, just before sunset, two moments of dusk, and midnight. A temporary script set the hour for them. It is not in this commit. Wembits and eggs can be made out in all six.
- **Pause,** in the same run, with the sky following the world's own clock:

```
before pause: day part 0.002764, sun pitch -0.8617
still paused: day part 0.002764, sun pitch -0.8617   (4 seconds later)
running:      day part 0.003597, sun pitch -1.1214   (3 seconds after going on)
```

- **Not seen:** a whole day of an hour going by. The script jumped from hour to hour, so the eye had only four seconds to get used to each. The first dusk picture may be darker than dusk will be in play.
- **Not measured:** what the sky costs in speed.

## For you to try

- Is the night too dark, or too light?
- A new world starts at sunrise. Is it too dim for the first minutes?

## Questions

None.
