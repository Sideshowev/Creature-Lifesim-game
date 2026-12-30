# Report 0149: getting up after a sleep

## Done

- `SimWorld.h/.cpp`: `UpAtStep`, in `CanWalk` and `KeepApart`.
- `SimSaveFields.h`: the new field, at the end of its list. A creature is now 110816 bytes.
- `SimWembitActor.cpp`: jumps up in 0.35 seconds when it is afraid.
- `SimBreedingTests.cpp`: one new test.

## Not done

- A wembit that falls asleep while the hand carries it, or is picked up as it wakes, was not
  looked at.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0149.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 256 run, 0 failed. One is new: the soonest that any of 20 walked was 2.6
  seconds after waking when calm, and 0.4 seconds when afraid.
- Behaviour checks: 16 run, **1 failed: Punishment**. It is left failing, for these reasons:
  - No lesson failed in it. Its first part needs a reading from 3 of 6 pairs and got 2. A
    pair gives a reading only if the twin that is not slapped happens to push the toy.
  - I ran this check with `--full` for 13 seeds on the code before this job and after it:

    | | Before | After |
    |---|---|---|
    | Pairs with a reading, of 156 | 69 | 64 |
    | Of those, slapped twin pushed less | 69 | 64 |
    | Came to avoid the hand | 146 of 155 | 150 of 156 |
    | Runs that passed, of 13 | 6 | 4 |

  - So the check fails about as often without this job, for lack of readings. The passes in
    earlier reports were partly luck. It needs more pairs, or to go on until it has enough
    readings. Checks are GSERVER's part, so it was not changed here.
- Measured in 5 open valleys for 4 hours, with 10 and with 30 founders: energy, eggs and
  bites are as in report 0148, and nobody starved.
- A test script, not in this commit, filmed one that sat up, stood, stretched and then stood
  ready. It did not walk off in that film. A second row shows it from close by as it steps
  aside from a sleeper, which stays where it is: this was open from report 0148.
- Not tested: the frightened jump up on film. A save from before this job was not loaded;
  the general test for older saves passes.

## Questions

- For GSERVER: can the Punishment check gather pairs until it has enough readings?
