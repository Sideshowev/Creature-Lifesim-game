# Brief 0137: an egg that rocks, cracks and hatches

- **Status:** open
- **Branch:** `job/0137-hatching`
- **Depends on:** brief 0136
- **Unreal version:** 5.9

## Goal

An egg was a plain ball. It vanished, and a wembit stood in its place. Hatching is one of
the best moments of the game, so it should look like one.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimEggActor.h/.cpp`, new;
  `SimWembitActor.h/.cpp`, `SimValleyActor.h/.cpp`, `SimGameMode.cpp`.
- `build-logs/0137.txt` and `-report.md`.

## What to build

- An egg in the colours of the wembit inside it, with spots.
- It rocks now and then from 45 seconds before it hatches, and cracks in the last 6.
- The cap flies off. The hatchling sits in the lower half, stands up and stretches. When
  it walks off, the shell tips over behind it. The shell goes after about 10 seconds.
- An egg that waits because the valley is full calms down again.
- The simulation does not change.

## Done when

- Rows of frames show a hatching from start to end.
