# Report 0146: wembits scold the thief

## Done

- `SimWorld.h/.cpp`, `SimSnaggle.cpp`: `GetScoldedId`, `Scold`, `SnaggleShoves`.
- `SimWembitActor.h/.cpp`, `SimWembitAnim.h/.cpp`: cross, and shakes a fist.
- `SimSnaggleActor.cpp`, `SimSnaggleAnim.h/.cpp`: ears back, low when it raids, head up a
  little when it carries.
- `SimSnaggleTests.cpp`: dropped for two and three that scold and not for one; those in its
  way are moved aside unhurt.

## Not done

- There is no sound for the scolding.
- A sleeping wembit is not moved aside, so the Snaggle still walks through one.
- A charging Snaggle does not shove. It strikes, as before.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0146.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 250 run, 0 failed. Two are new.
- Behaviour checks: 16 run, 0 failed.
- Measured in 12 valleys with 10 grown wembits for 8 hours each. Without scolding or
  shoving: 87 raids, none dropped, 166 strikes. With both: 105 raids, 20 dropped, 145
  strikes. The Snaggle killed nobody in either. The runs differ by chance too, so this
  shows that strikes did not clearly rise, not that they fell.
- A test script, not in this commit, filmed one raid several times. It put the wembits by
  the food and made them grown. The film showed the Snaggle walking through a wembit, which
  is why the shove was added; after it the wembit ended up beside the Snaggle.
- In the film one wembit scolded and the Snaggle kept the food. Two that make it drop the
  food were tested in the simulation only.
- The last change made the fist bigger. It was filmed from too close: the arm shows, the
  whole wembit does not.
- Not tested: the low run-in on film, scolding indoors or on a ramp, a shove at the edge of
  a raised floor.

## Questions

- None.
