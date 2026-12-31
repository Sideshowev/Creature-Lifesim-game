# Job 0333: yawns that spread

## Done

- `SimWembitActor.cpp`, `.h`: `SpreadYawn`, called once at the widest point of each yawn. A wembit that caught a yawn
  yawns even when it is not sleepy.

## Not done

- The Snaggle neither catches a yawn nor gives one.

## Build

A full rebuild passed (`-DisableAdaptiveUnity`), 125 warnings, all C4251. Output in `0333.txt`.

## Tested

- 287 tests, 0 failed.
- Six wembits for two minutes, by a test script that is not committed: one kept sleepy, four awake around it and one
  with its back to them. The sleepy one yawned 7 times. Its second yawn was followed by one other, its fifth by three
  others, 2.7 to 6.4 seconds later. The one that looked away never yawned.
- One picture of two that yawn at once, from some way off. Walking wembits were not filmed.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
