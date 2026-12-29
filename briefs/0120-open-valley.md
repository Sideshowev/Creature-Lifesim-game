# Brief 0120: the open valley

- **Status:** open
- **Branch:** `job/0120-open-valley`
- **Depends on:** brief 0119
- **Unreal version:** 5.9

## Goal

The developer wants an open valley with cottages and tree houses. This is the
first step: the space. Cottage walls and roofs come next, then tree houses
with ramps.

## Files

In `CreaturesLifeSimGame/Source/`: new `SimCore/Public/SimOpenValley.h`,
`SimCore/Private/SimOpenValley.cpp` and `SimCoreTests/SimOpenValleyTests.cpp`;
`SimCore/Public/SimCreatureGenes.h`, `SimCore/Public/SimNumberGenes.h`;
`CreaturesLifeSimGame/SimValleyActor.cpp`, `SimCaretakerPawn.cpp`,
`SimGameMode.cpp`. Also `build-logs/0120.txt`, `.png` and `-report.md`.

## What to build

- Seven meadows of 20 by 16 metres joined into one open space, with three
  cottage plots at the edges, each through a doorway. Fourteen plants.
- Wembits see 18 metres instead of 12. The gene may go from 9 to 24.
- Wild ground all around, wooden-coloured cottage floors, and no gaps between
  meadows. The first view looks over the nursery to the meadows. The camera
  can reach every place.

## Do not

- No change to the test valley, the save or worlds already saved.
- No walls, roofs, trees or ramps yet.

## Done when

- [ ] A family of six and one of sixteen stay alive for 24 hours of play with
      nobody helping.
- [ ] A new world in the game is the open valley, and wembits go out into it.
- [ ] The Unreal build ends with `Result: Succeeded`, with no new kind of
      warning, and `run-tests.ps1` passes.
