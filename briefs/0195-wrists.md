# 0195: Hands that belong to their arms

Status: ready
Branch: job/0195-wrists
Depends on: 0194
Unreal version: 5.9

## Goal

The developer saw it: the hands look as if they are not attached to the arms, and they twist in
unnatural ways. Mend the arm itself, and the way it reaches.

## Files

- `CreaturesLifeSimGame/Content/Wembit/SK_Wembit.uasset`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitAnim.h/.cpp`

## What to build

1. In the model, the elbow goes to the middle of the arm and the wrist to where the arm is thinnest.
   The skin bends smoothly at both. At rest nothing about its look changes.
2. When a hand reaches for something, the whole arm shares the twist, the elbow and the hand look for
   an easy way to lie, and a wrist never bends further than a wrist can.
3. The check of the holding film also measures the bend and the twist of each wrist in every frame.

## Done when

- Holding, washing, scolding and pushing have been filmed close up and looked at, the whole arm and
  not only the palm.
- No wrist bends or twists further than its limit while it holds, and the palms still touch.
- All tests pass, and a clean rebuild has no errors.
