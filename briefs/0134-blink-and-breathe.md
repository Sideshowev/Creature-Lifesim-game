# Brief 0134: wembits blink and breathe

- **Status:** open
- **Branch:** `job/0134-blink-and-breathe`
- **Depends on:** brief 0133
- **Unreal version:** 5.9

## Goal

A wembit that stands still looks alive. Until now it blinked at the same moment of
every round of its animation, never when happy or scared, and its breath hardly showed.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`,
  `SimWembitAnim.h/.cpp`.
- `build-logs/0134.txt` and `-report.md`.

## What to build

- Each wembit blinks in its own time, now and then twice. Slowly when sleepy, seldom
  when scared. A mood still decides how far the eyes are open.
- The eyes close under a scratch, squeeze shut at a slap, and close bit by bit when it
  falls asleep.
- The chest swells and rises with each breath. Faster and deeper after a run, when it
  pants, or in a fright, and calm again bit by bit.

## Done when

- Pictures show the eyes, and the time between blinks is measured.
