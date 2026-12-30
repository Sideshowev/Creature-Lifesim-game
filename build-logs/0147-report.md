# Report 0147: the untested corners of 0141 to 0146

## Done

- `SimSnaggle.cpp`, `SimWorld.h`: the Snaggle goes round one that sleeps or is dead.
- `SimWorld.cpp`: `GetHeldId` also counts two who stand on either side of an opening.
  Before, a baby on the ramp beside its mother on the deck was not calmed.
- `SimBreedingTests.cpp`, `SimSnaggleTests.cpp`: four new tests.

## Not done

- If the Snaggle's goal, or the opening it walks to, is within 0.9 m of a sleeper, it does
  not go round, so it can still walk over that one. Otherwise it might never get there.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0147.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 254 run, 0 failed. Four are new. With the two fixes taken out, the two
  tests of them fail.
- Behaviour checks: 16 run, 0 failed.
- These worked without a fix: play in a room of 3.2 by 3.2 m, saving in the middle of a game,
  a raid and a scolding, a baby and an orphan finding the parent up the ramp, two upset
  babies, a shove at the edge of the deck.
- A save written by the code from before 0141 loaded, and its 6 creatures lived on for 2
  hours, played and were all alive. It is not in this commit.
- Measured in 6 crowded valleys (36 grown wembits and 6 eggs each, 6 hours), where food runs
  short: 40 of 343 starved. Without waiting 35 of 343, without play 39 of 347. That is no
  clear difference, but a small harm from waiting is not ruled out.
- Test scripts, not in this commit, filmed the scolding with the whole wembit in the
  picture, and a hug in the tree house.
- Not tested: play on film indoors, the Snaggle going round a sleeper on film.

## Questions

- None.
