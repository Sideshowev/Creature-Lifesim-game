# Brief 0123: the real wembit

- **Status:** open
- **Branch:** `job/0123-real-wembit`
- **Depends on:** brief 0122
- **Unreal version:** 5.9

## Goal

Wembits look like wembits. The developer's model takes the place of the ball
and the cone.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new
  `SimWembitActor.h/.cpp`; `SimValleyActor.h/.cpp`, `SimGameMode.cpp`.
- `build-logs/0123.txt` and `-report.md`. The picture stays out of the repository, like
  the model.

## What to build

- Each wembit is the model in `Content/Wembit`, as tall as its genes say. At a
  size of 1 it is 0.70 m tall, as the plain shape was.
- It walks when it moves, stands idle when it does not, and lies on its side
  with its eyes shut when it sleeps or is dead.
- Without the model the game works as before, with plain shapes. The model stays
  out of the repository until the developer says otherwise.

## Not in this job

Moods on the face, fur colours from genes, a lighter model for far away, and
blending from one movement to the next.

## Done when

- The game shows six wembits at a steady frame rate, with a picture for the developer.
- The simulation tests still pass, and the full rebuild has no new warnings.
