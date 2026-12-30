# Brief 0151: the Snaggle goes round things

- **Status:** open
- **Branch:** `job/0151-snaggle-goes-round`
- **Depends on:** brief 0150
- **Unreal version:** 5.9

## Goal

The Snaggle walked through plants, toys and machines.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h`, `SimSnaggle.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimSnaggleTests.cpp`: two new tests.
- `build-logs/0151.txt` and `-report.md`.

## What to build

- It keeps 0.8 of a thing's radius and 0.45 m from the middle of a plant, toy, machine,
  gadget or egg, and 0.9 m from a wembit that sleeps or is dead.
- Things that stand so close together that it does not fit between are one group. It goes
  round all of it on one side, and not on a side that ends at the edge of the place.
- It still gets at food at the foot of a plant, and gets to its den.
- Not while it charges.

## Done when

- A measurement shows that it no longer walks through things, does not get stuck, and eats
  as much, and the tests and behaviour checks pass.
