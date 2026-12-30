# Report 0153: long and short fur

## Done

- `Tools/wembit_fur.py`: adds the shape `fur_long` to the wembit model. The corner of a hair
  that lies opposite its shortest side is its tip. All 48,094 hairs have one, and so have
  those of the two lighter versions. The longest hairs, on the tail, grow less than the rest,
  because at twice their length they looked like spikes.
- `SimWembitActor.cpp`: the gene sets the shape. The hairs are about a centimeter long, so
  it shows more than the gene says: 1.5 is fur of twice the length, 0.6 of about a third.

## Not done

- **The model is not in this commit**, as before. The tool was run on this PC's copy. Any
  other copy needs `wembit_fur.py` too, after `wembit_far.py`. Without it the game works and
  all fur has the same length.
- Babies have no fur of their own kind.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0153.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 260 run, 0 failed. The simulation did not change, so the behaviour
  checks were not run.
- A test script, not in this commit, filmed three wembits that differ in this gene alone
  (0.6, 1.0 and 1.5), from the front and the side. They look sleek, standard and shaggy. From
  6 and 14 metres they were filmed too, and nothing looked broken.
- Not tested: what it costs with many shaggy wembits in view, the game with a model without
  the shape, long fur in dark colours, and long fur asleep or in a hug.

## Questions

- None.
