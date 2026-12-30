# Brief 0163: nobody stands in a wall

- **Status:** open
- **Branch:** `job/0163-out-of-the-walls`
- **Depends on:** brief 0162
- **Unreal version:** 5.9

## Goal

A wall or railing is drawn on the edge of its area, and a wembit could walk right to that edge.
It then stood inside the wall. Wembits, the Snaggle and things that are pushed or put down should keep beside it.

## Files

- `CreaturesLifeSimGame/Source/SimCore/Public/SimWorld.h`, `Private/SimWorld.cpp` and
  `Private/SimSnaggle.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimOpenValleyTests.cpp`.
- `build-logs/0163.txt` and `-report.md`.

## What to build

- They keep about half a body's width off every edge that has no opening there. Doorways and the
  open edges between meadows stay as they are.
- Nobody walks on the spot against a wall because of it.
- A test that finds wembits in walls.

## Done when

- A measurement before and after and the pictures show it, and the build, the tests and the 16
  behaviour checks pass.
