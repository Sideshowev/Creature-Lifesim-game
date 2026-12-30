# Brief 0124: a better walk, and moods

- **Status:** open
- **Branch:** `job/0124-walk-and-moods`
- **Depends on:** brief 0123
- **Unreal version:** 5.9

## Goal

A wembit eases from one movement into the next, takes steps that fit how fast
it goes, and shows what it feels.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new
  `SimWembitAnim.h/.cpp`; `SimWembitActor.h/.cpp`.
- `build-logs/0124.txt` and `-report.md`.

## What to build

- An animation instance in C++ that blends a stand, the stand before it, and the
  walk. The legs swing 1.8 times as far as in the model's own walk.
- Moods: scared from fear; happy or cross for 8 seconds after a scratch or a
  slap; otherwise the strongest of pain (sad), hunger, tiredness and boredom, once
  it is 0.4 or more; otherwise calm. The face keeps the mood during a walk.
- It lies down and gets up over 0.6 seconds, and breathes while it sleeps.
- The simulation does not change.

## Done when

- Pictures show each mood and the walk.
- The simulation tests still pass, and the full rebuild has no new warnings.
