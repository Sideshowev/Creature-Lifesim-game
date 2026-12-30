# Report 0155: fluffy babies

## Done

- `SimWembitActor.cpp`: the length of the fur is now set where a wembit grows (`Grow`) and
  not where it is dyed (`Dress`). A baby's fur is 0.7 longer against its body, a child's half
  of that, and it changes slowly. At most it is 1.4 longer.

## Not done

- The model is not in this commit, as before. Without the shape from `Tools/wembit_fur.py`
  babies have the same fur as the others.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0155.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 261 run, 0 failed. The simulation did not change, so the behaviour
  checks were not run.
- A test script, not in this commit, filmed a grown wembit and three babies with short,
  standard and long fur. It ran twice, with the model and with an older one without the
  shape. With the shape the babies have a downy outline. It is a small difference, seen from
  near by. The older model gave no errors.
- Long fur in a hug (mother and baby) and asleep: nothing looked wrong. In the hug the baby
  is mostly hidden behind its mother from where the camera stood.
- Not tested: a child on film, a baby losing its down as it grows, and what it costs with
  many babies in view.

## Questions

- None.
