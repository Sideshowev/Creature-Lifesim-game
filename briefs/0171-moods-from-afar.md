# 0171: Hungry and bored show from afar

Status: ready
Branch: job/0171-moods-from-afar
Depends on: 0170
Unreal version: 5.9

## Goal

From the distance of the follow camera (6 m back, 4 m up) a hungry and a bored wembit can be told from a calm one by
how they stand and move. Until now all three sat down in much the same way, and only the face differed.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitAnim.h` and `.cpp`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.cpp`

## What to build

1. A hungry wembit with nothing to do stays on its feet, rubs its belly, and doubles over now and then.
2. A bored one rocks from side to side, lolls its head, swings its tail, and kicks its feet when it sits.
3. Both stop at once when it does something else. No icons and no text.
4. The simulation does not change.

## Done when

- Eight moods have been filmed side by side, from the follow camera's distance and close up.
- All tests pass and a clean rebuild has no errors.
