# Brief 0129: every wembit in its own coat

- **Status:** open
- **Branch:** `job/0129-wembit-coats`
- **Depends on:** job 0126a, which also holds jobs 0128 and 0201
- **Unreal version:** 5.9

## Goal

The genes for looks have been inherited since the start, and nothing on screen showed
them. Now a wembit can be told from the others at a glance, and a child takes after
its parents.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`,
  `SimWembitAnim.h/.cpp`.
- `build-logs/0129.txt` and `-report.md`.
- Three materials in `Content/Wembit/Materials`, `MG_Wembit_Body`, `_Fur` and `_Face`.
  They stay out of the repository with the model.

## What to build

- The coat, the dapples and the eyes take their colors from the genes. Skin, nose,
  inner ears and feet keep theirs.
- The standard wembit looks as it was painted, cream with sage dapples.
- Few dapples fade away. Many come as new ones, in places that differ from wembit to
  wembit.
- The size of ears, feelers and tail.
- Without the new materials every wembit has the painted coat.

## Done when

- Pictures show the five starters, each as `SimGenome.cpp` describes it, and wembits
  with stronger colors.
