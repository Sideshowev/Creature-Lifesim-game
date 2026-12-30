# 0173: What the Snaggle is up to shows from afar

Status: ready
Branch: job/0173-snaggle-from-afar
Depends on: 0172
Unreal version: 5.9

## Goal

From the distance of the follow camera a player sees at once that the Snaggle warns. Until now a warning was a lowered
head, which from above looked like eating. Looking for food, stealing up on an egg and plain roaming, which were one and
the same walk, differ as well.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimSnaggleAnim.h` and `.cpp`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimSnaggleActor.cpp`

## What to build

1. A warning begins with rearing up: front high, head up, then down hard. Before the next time it stamps with one foot.
   It bristles more. The hind feet stay on the ground.
2. Looking for food: the nose is low and sweeps from side to side.
3. Stealing up on an egg: low, ears back, head still.
4. No icons and no text. The simulation does not change.

## Done when

- Twelve states have been filmed side by side from about the follow camera's distance, before and after, and a warning
  from its side.
- All tests pass and a clean rebuild has no errors.
