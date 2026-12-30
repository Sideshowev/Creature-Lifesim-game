# Brief 0136: the Snaggle reacts to the hand, lies down to sleep and eats properly

- **Status:** open
- **Branch:** `job/0136-snaggle-polish`
- **Depends on:** brief 0135
- **Unreal version:** 5.9

## Goal

Rows of frames of the Snaggle showed: no reaction to a scratch or a slap, sleep on half
bent legs, and a head that hardly moved while it ate.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimSnaggleActor.h/.cpp`,
  `SimSnaggleAnim.h/.cpp`.
- `build-logs/0136.txt` and `-report.md`.

## What to build

- A scratch from a hand it trusts: nose up, eyes shut, it leans into the hand and thumps
  a hind foot. From a hand it does not know yet: a small start.
- A slap: it ducks, shuts its eyes and turns its head away.
- Sleep: it lies on its belly with its chin low, and shakes its coat when it is up again.
- Eating: down for a bite, up to chew. Its breath can be seen.
- The simulation does not change.

## Done when

- Rows of frames show each of them.
