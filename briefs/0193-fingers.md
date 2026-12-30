# 0193: Fingers that close on things

Status: ready
Branch: job/0193-fingers
Depends on: 0192
Unreal version: 5.9

## Goal

A wembit's hand closes to the size of the thing it holds. Until now palm, fingers and thumb were one stiff piece.

## Files

- `CreaturesLifeSimGame/Content/Wembit/SK_Wembit.uasset`, `SK_Wembit_Skeleton.uasset`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitAnim.cpp`

## What to build

1. Two bones in each of the three fingers and in the thumb, in both hands: 16 new bones. The shape at rest, the old bones and the
   materials stay as they are.
2. Whenever the palms lie on something, each finger bends at its knuckle and then at its joint until its skin meets the surface. The
   hand cups itself a little where a finger is too short.
3. The hand that is shaken at a thief is a fist.

## Done when

- The gap between each finger and the thing has been measured on the skin of the model in every frame of holding: at most half a
  centimetre.
- The model at rest is the same as before.
- The model files hold no names or folders of the PC they were made on.
- All tests pass, and a clean rebuild has no errors.
