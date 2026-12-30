# 0187: Not through things

Status: ready
Branch: job/0187-through-things
Depends on: 0186
Unreal version: 5.9

## Goal

Wembits do not go through things on screen: not through fruit, balls or each other, and they do not sleep on top of them.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.h/.cpp`

## What to build

1. On screen a wembit that walks goes round a fruit, a ball or another wembit, on the side it passes on anyway. The one that
   walks makes way for one that stands or sleeps. Two that walk make way by half each.
2. One that sleeps lies beside such a thing.
3. The thing that it is going for, holds or eats is left out, and so are pairs that hold each other, court or play.
4. Nothing changes in the simulation.

## Done when

- Each kind of crossing has been filmed.
- All tests pass and a clean rebuild has no errors.
