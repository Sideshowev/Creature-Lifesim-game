# Brief 0122: a tree house with a ramp

- **Status:** open
- **Branch:** `job/0122-tree-house`
- **Depends on:** brief 0121
- **Unreal version:** 5.9

## Goal

The first tree house: a room up in a tree, a deck in front of it, and a ramp
up to it that wembits use of their own accord. The developer chose tree houses
with a way up. Creatures only walk, so it is a ramp and not a ladder.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `Public/SimWorld.h`,
  `Public/SimOpenValley.h`, `Public/SimPlay.h`, `Private/SimWorld.cpp`,
  `Private/SimOpenValley.cpp`, `Private/SimSaveFields.h`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimOpenValleyTests.cpp`.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new
  `SimTreeHouseActor.h/.cpp`; `SimCottageActor.h/.cpp`, `SimGameMode.cpp`,
  `SimHud.cpp`, `SimLampActor.h/.cpp`, `SimPlayerController.cpp`,
  `SimValleyActor.h/.cpp`.
- `build-logs/0122.txt`, `.png` and `-report.md`.

## What to build

- An area has a floor height and a slope, saved with the world. An older save
  has none, and stays flat. Walking, sight and reach do not change.
- A ramp, a deck with a fruit plant, and a room with a bed and a toy, 2.4 m up,
  beside the meadow the wembits use most. The number of plants stays 14.
- Everything in the game stands on its own floor. The hand finds the nearest
  floor in the line of sight.
- Planks, railings, posts, a trunk and leaves. The room's walls and roof come
  from the cottages. Roof, near walls and leaves fade when the camera is near.

## Do not

- No falling, climbing or stairs. No new kind of object.

## Done when

- [ ] In trials of 24 hours of play, most of a family of six has been up to the room.
- [ ] No floor has a step where two areas join.
- [ ] The Unreal build ends with `Result: Succeeded`, with no new kind of
      warning, and `run-tests.ps1` passes.
