# Report 0127: the Snaggle's real body

## Done

- `SimSnaggleAnim.h/.cpp` (new): works out every bone in code: steps, gallop, breath,
  ears, eyelids, warning, eating, charging and sleep.
- `SimSnaggleActor.h/.cpp` (new): shows each Snaggle with its model, turns it, and
  chooses what it looks at.
- `SimValleyActor.h/.cpp`, `SimGameMode.cpp`: the plain shapes step aside when the
  model is there.

## Not done

- The model, `Content/Snaggle`, is not in this commit. A fresh copy of the repository
  shows plain shapes. A packaged game needs the folder added to "always cook".
- Its mouth does not open, and its brows do not move. The model has them in one piece.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0127.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 240 run, 0 failed. Nothing in the simulation changed.
- A test script, not in this commit, played the game and took pictures of it walking,
  warning, eating, leaving, asleep, and just after a charge.
- Feet: while a foot was on the ground it slid at 0.06 metres a second, with the
  Snaggle walking at 0.7. The first version slid at 0.24, because the leg was
  measured to the sole and not to the ankle.
- The model's folder was moved away for one run. The Snaggle was drawn from plain
  shapes. The folder was put back.
- 3.8 ms a frame.
- Not tested: the movement seen in motion, since only pictures were seen; the gallop
  in a picture; its look at a trusted hand; more than one Snaggle.

## Questions

- May the model go into the public repository? Until then the other PC shows plain
  shapes.
