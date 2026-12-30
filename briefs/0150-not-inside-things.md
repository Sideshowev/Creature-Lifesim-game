# Brief 0150: wembits do not stand inside things

- **Status:** open
- **Branch:** `job/0150-not-inside-things`
- **Depends on:** brief 0149
- **Unreal version:** 5.9

## Goal

Wembits stood in tree trunks and toys, and walked through them.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h/.cpp`.
- `CreaturesLifeSimGame/Source/SimCoreTests/`: `SimBreedingTests.cpp` (one new test, one
  changed), `SimOpenValleyTests.cpp` (one changed).
- `build-logs/0150.txt` and `-report.md`.

## What to build

- An awake wembit keeps 0.8 of a thing's radius, and 0.15 m times its size, from the middle
  of a plant, toy, machine, switch, gadget or egg. If it walks, it goes round.
- Not for beds, doors, food and hazards, and not where a thing stands in a narrow opening.
- One that wants to wander to a place inside a thing chooses another.
- Fruit in the middle of a plant can still be eaten.

## Done when

- A measurement shows fewer overlaps and no harm to food, young or visits to the tree
  house, and the tests and behaviour checks pass.
