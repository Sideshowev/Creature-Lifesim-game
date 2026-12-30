# Brief 0135: look at the movement in motion, and fix falling asleep

- **Status:** open
- **Branch:** `job/0135-movement-in-motion`
- **Depends on:** brief 0134
- **Unreal version:** 5.9

## Goal

So far the movements were judged from single pictures. Film each of them as a row of
frames, and mend what looks wrong.

What the rows showed: a wembit fell asleep like a plank that topples, in 0.6 seconds,
slept with its arms stuck out, and stood up again the same way.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`,
  `SimWembitAnim.h/.cpp`.
- `build-logs/0135.txt` and `-report.md`.

## What to build

- Falling asleep: it shuts its eyes, sits down, rolls on its side and curls up.
- Waking: the same way back, faster, and then a stretch, unless it walks off, is scared
  or has something in its hands.
- A sleeper breathes with its chest. Before, the whole wembit grew and shrank.

## Done when

- Rows of frames show it, and the sitter does not float.
