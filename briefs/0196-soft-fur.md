# 0196: Soft edges to the fur

Status: ready
Branch: job/0196-soft-fur
Depends on: 0195
Unreal version: 5.9

## Goal

The developer saw it: the wembits look as if they have sharp, jagged edges. Make their outline soft.

## Files

- `CreaturesLifeSimGame/Content/Wembit/Materials/M_Wembit_Fur.uasset`, `MG_Wembit_Fur.uasset` and
  `MW_Wembit_Fur.uasset`

## What to build

A hair that is seen from behind is lit as the skin that it grows on, and not as if it faced the other way.

## Done when

- Ears, tail and body have been filmed close up before and after, and no black hairs stand along a lit edge.
- All tests pass, and a clean rebuild has no errors.
