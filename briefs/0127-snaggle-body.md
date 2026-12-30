# Brief 0127: the Snaggle's real body

- **Status:** open
- **Branch:** `job/0127-snaggle-body`
- **Depends on:** brief 0126
- **Unreal version:** 5.9

## Goal

The Snaggle on screen is its real model and moves like a heavy, grumpy animal.
Without the model the game still runs and draws it from plain shapes.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new `SimSnaggleActor.h/.cpp`
  and `SimSnaggleAnim.h/.cpp`; `SimValleyActor.h/.cpp`, `SimGameMode.cpp`.
- `build-logs/0127.txt` and `-report.md`.
- The model is `Content/Snaggle`. It stays out of the repository until the developer
  says otherwise, like the wembit's.

## What to build

- Every bone is worked out in code from what the Snaggle is doing. There are no
  recorded animations.
- The feet go by the ground covered: longer steps and then a gallop as it gets
  faster, and no sliding.
- It breathes, blinks, flicks its ears and looks about. It looks at the one it warns
  or charges, and at a hand that it trusts.
- Warning: head low, ears back, shakes, bristles, and stamps a front foot.
- Eating: head down, chews. Asleep: lies low with its eyes shut.
- It turns towards where it is going instead of jumping round.

## Done when

- Pictures show each of these, the feet are measured, and it still shows as plain
  shapes when the model is not there.
