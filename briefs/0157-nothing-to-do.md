# Brief 0157: with nothing to do

- **Status:** open
- **Branch:** `job/0157-nothing-to-do`
- **Depends on:** brief 0156
- **Unreal version:** 5.9

## Goal

Wembits spend about half of their waking time standing still. They looked like statues then.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.h` and `.cpp`.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitAnim.h` and `.cpp`.
- `build-logs/0157.txt` and `-report.md`.

## What to build

- One that stands about with nothing to do washes its face, scratches an ear, sniffs at the
  ground or stretches, with pauses in between. After a while it sits down. It stops at once
  when it walks, is touched, is afraid or is busy with another.
- One that wants to put something down with empty hands does not stoop.
- On screen only. What wembits do and decide stays as it is.

## Done when

- The pictures show each movement, none goes on while it walks away, the build passes and
  the tests pass.
