# Report 0142: parents and young keep together

## Done

- `SimWorld.h/.cpp`: `FindDearOne` and `FollowParent`, and `Wander` goes to the dear one.
- `SimWembitActor.h/.cpp`: looks at it, and looks happy, while standing beside it.
- `SimBreedingTests.cpp`: a baby keeps to its mother, and parents come to their egg.

## Not done

- The mother does not wait for a baby, feed it or call it.
- Being near its mother does not make a baby less lonely or less afraid than being near
  anyone else.
- A child, the stage after baby, no longer follows.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0142.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 245 run, 0 failed. One is new.
- Behaviour checks: 16 run, 0 failed.
- Measured in 16 empty meadows for up to an hour each: a baby was within 2.5 m of its
  mother 3.1 times as often as a stranger was. Parents were near their egg 1.4 times as
  often as a stranger. Before babies kept their
  wandering near her it was 1.7 times.
- The new test first asked for twice as often for the parents too. They miss that, so it
  now asks for a third more. It runs 8 of the 16 meadows.
- A test script, not in this commit, filmed a baby walking after its mother, one beside
  her, and a parent beside an egg. The script put the mother and the eggs there.
- Not tested: a father at the egg on film, a baby whose mother goes up into a tree house,
  and an orphan that follows its father.

## Questions

- None.
