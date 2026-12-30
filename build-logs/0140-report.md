# Report 0140: the Snaggle notices a touch in its sleep, and dreams

## Done

- `SimSnaggle.cpp`: a scratch from a hand it trusts less than 0.3 wakes it.
- `SimSnaggleActor.cpp`: the peek, a weaker lean while asleep, and when it dreams.
- `SimSnaggleAnim.h/.cpp`: `Dream`.
- `SimSnaggleTests.cpp`: a strange hand wakes it and a known one does not.

## Not done

- A hand that only comes near does not wake it, and neither does a voice or a wembit.
- The dream is slight. The ears can be seen to twitch, the paws hardly.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0140.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 243 run, 0 failed. One is new.
- Behaviour checks: 16 run, 0 failed.
- A test script, not in this commit, filmed a scratch from a known hand, a dream, and a
  strange hand that woke it. The script set how tired and how trusting the Snaggle was.
- Not tested: a slap in its sleep, and sleep in its den at night.

## Questions

- None.
