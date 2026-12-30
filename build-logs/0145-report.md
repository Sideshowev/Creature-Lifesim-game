# Report 0145: a parent comforts its baby, and waits for it

## Done

- `SimWorld.h/.cpp`: `ComforterOf`, `UpsetBabyOf`, `GetHeldId`, `Comfort`, `WaitsForBaby`.
- `SimWembitActor.h/.cpp`, `SimWembitAnim.h/.cpp`: the hug.
- `SimBreedingTests.cpp`: held by its mother, or by its father if she is dead, but not by a
  stranger or by a mother who is afraid.

## Not done

- Only babies are comforted, and only by a parent.
- One slap gives 0.15 of pain, so it takes more than one to send a baby to its mother.
- The heads of the two overlap a little in the hug.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0145.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 248 run, 0 failed. One is new.
- Behaviour checks: 16 run, 0 failed.
- Measured in the new test: a badly frightened baby was calm after 10 seconds with its
  mother or father, and after 45 with only a stranger, or with a mother who was afraid.
- Measured in 16 empty meadows for up to an hour each: with the waiting a baby was near its
  mother 24 % more of the time than without it. The waiting has no test of its own.
- A test script, not in this commit, filmed a hug. It put the two close together and made
  the baby afraid.
- Not tested: a hug indoors or on a ramp, two upset babies at once, a baby frightened by the
  Snaggle, and what waiting does to a hungry mother.

## Questions

- None.
