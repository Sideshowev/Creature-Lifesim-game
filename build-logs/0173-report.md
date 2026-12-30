# Report 0173: what the Snaggle is up to shows from afar

## Done

- `SimSnaggleAnim.h`, `SimSnaggleAnim.cpp`, `SimSnaggleActor.cpp`: a warning now begins with the Snaggle rearing up and
  coming down hard on its front feet, and it does so again about every second and a half. Looking for food it sweeps its
  nose over the ground. Stealing up on an egg it goes low with its ears back.

## Not done

- Tired still looks like resting, but for the eyelids. It does no harm, so it was left.
- Stealing up on an egg is the least clear of the three: from above it is a low head that keeps still.
- There is no sound or dust when the front feet come down.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in `build-logs/0173.txt`.

## Tested

- All 274 tests: 0 failed.
- Filmed with the world paused, the state set and the walking done by the script, before and after: resting, tired,
  warning, eating, asleep, scratched, roaming, looking for food, stealing up on an egg, raiding, carrying off, charging.
  The start of a warning also from its side: the hind feet stay down.
- Judged from still pictures, by the one who made it.
- Not tested: a warning in ordinary play, with a wembit in front of it, and one that turns into a charge half way up.
- The 16 behaviour checks were not run, because the simulation is the same as in 0168.

## Questions

- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
