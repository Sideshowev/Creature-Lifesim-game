# 0174: The moods in ordinary play

Status: ready
Branch: job/0174-moods-in-play
Depends on: 0173
Unreal version: 5.9

## Goal

The body language of 0171 and 0172 does not flicker in ordinary play, and the Snaggle's new warning works with a
wembit in front of it.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.cpp`

## What to build

1. The body goes by the mood that the face shows, which stays for three seconds at least unless something happens to
   the wembit. Until now it went by the mood of the moment.
2. The simulation does not change.

## Done when

- How long the moods last has been measured over hours of simulated play.
- A real warning, one that nobody heeds and that becomes a charge, and the moods of children and of grown wembits have
  been filmed.
- All tests pass and a clean rebuild has no errors.
