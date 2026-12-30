# 0170: The Snaggle turns round before it walks off

Status: ready
Branch: job/0170-turning-elsewhere
Depends on: 0169
Unreal version: 5.9

## Goal

A calm Snaggle that sets off another way turns round first, head before body, as the wembits do since 0169. Until now
it slid backwards while it spun. Turns with something in the arms or the mouth, and on the ramp, look right too.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimSnaggleActor.h` and `.cpp`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimValleyActor.h` and `.cpp`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.cpp`

## What to build

1. While it rests, roams, looks for food or an egg, or carries an egg, the drawn Snaggle keeps its place until less than
   45 degrees are left, at most 45 cm behind, and then catches up. In a raid, a warning, a charge or a flight it turns
   as before.
2. What it has in its mouth stays there meanwhile.
3. A wembit that is drawn behind on a ramp stands on the ramp where it is drawn.
4. The simulation does not change.

## Done when

- The turns have been filmed: the Snaggle, with and without something in its mouth, and a wembit with a ball, with a
  fruit and on the ramp.
- All tests pass and a clean rebuild has no errors.
