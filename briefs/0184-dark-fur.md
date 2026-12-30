# 0184: Dark fur

Status: ready
Branch: job/0184-dark-fur
Depends on: 0183
Unreal version: 5.9

## Goal

A dark wembit has as much shape and face as a light one, and still looks dark. The developer asked for it.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.cpp`

## What to build

1. A coat darker than a lightness of 0.68 gets dapples, ear tips and tail rings that are lighter than it, not darker.
2. A rich dark color that is much darker to the eye than grey is brought part of the way up to a least brightness.
3. Lighter coats stay exactly as they are.

## Done when

- Light and dark coats have been filmed from the same places before and after: sun, shade, follow camera, lamp, night.
- All tests pass and a clean rebuild has no errors.
