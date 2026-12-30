# 0178: Wembits greet each other

Status: ready
Branch: job/0178-greeting
Depends on: 0177
Unreal version: 5.9

## Goal

Wembits meet every few minutes, and nothing on screen showed it. Two that meet after a while greet each other.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`, `SimWembitAnim.h/.cpp`

## What to build

1. Two that were 5 m apart and come within 2.2 m look at each other, prick up their ears and nod, for 1.7 seconds. The
   same two not again within three minutes.
2. Young ones among themselves, family, and anyone with a baby also wave a paw, wag their tail and look happy.
3. Not when one of them sleeps, plays, is afraid, bites, hits or runs. One that walks greets only somebody ahead of it
   or beside it, and stops once it has gone past.
4. On screen only. The simulation does not change.

## Done when

- How often wembits meet, and for how long, has been measured.
- Real meetings and staged pairs have been filmed.
- All tests pass and a clean rebuild has no errors.
