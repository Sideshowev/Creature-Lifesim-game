# Brief 0128: a wembit that moves like it is alive

- **Status:** open
- **Branch:** `job/0128-wembit-alive`
- **Depends on:** brief 0127
- **Unreal version:** 5.9

## Goal

A wembit walks and runs without its feet sliding, looks at what is on its mind, and
is knocked off its feet when a Snaggle hits it.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`,
  `SimWembitAnim.h/.cpp`.
- `build-logs/0128.txt` and `-report.md`.

## What to build

- Steps worked out in code, on top of the standing moods. The feet go by the ground
  covered. Faster means longer steps, then a scamper with both feet off the ground.
- The body rocks, the arms swing, and the head stays level.
- The head turns to what the wembit has its mind on, if it can see it.
- Ears, feelers and tail lag behind turns and drops.
- It turns towards where it is going instead of jumping round.
- A Snaggle's hit throws it in a short arc, arms up. It lies dazed, then gets up.
- Only the picture changes. The simulation stays as it is.

## Done when

- Pictures show each of these, and the slip of a planted foot is measured.
