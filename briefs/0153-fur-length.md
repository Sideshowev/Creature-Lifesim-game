# Brief 0153: long and short fur

- **Status:** open
- **Branch:** `job/0153-fur-length`
- **Depends on:** brief 0152
- **Unreal version:** 5.9

## Goal

The gene for the length of the fur (`Looks.FurLength`, 0.6 to 1.5) shows on the wembit. It
is inherited already.

## Files

- `CreaturesLifeSimGame/Tools/wembit_fur.py`: new.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.cpp`.
- `build-logs/0153.txt` and `-report.md`.

## What to build

- A tool that gives the model a shape `fur_long`, in its full and its lighter versions: each
  hair is a triangle, and its tip moves away from its root.
- The actor sets that shape from the gene. A model without it keeps the fur that it has.

## Done when

- Three wembits with the shortest, the standard and the longest fur differ in a picture,
  the build passes and the tests pass.
