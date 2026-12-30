# 0169: Turning round before walking off

Status: ready
Branch: job/0169-in-motion
Depends on: 0168
Unreal version: 5.9

## Goal

A wembit that sets off another way turns round first, head before body, and then walks. Until now it slid off sideways
or backwards while it spun.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.h` and `.cpp`

## What to build

1. The drawn turn gets going and comes to rest softly. In a game of tag or in fear it stays as quick as before.
2. For a turn of more than 25 degrees the head goes first.
3. While more than 50 degrees are left, the drawn wembit keeps its place, at most 14 cm behind, and then catches up.
4. The simulation does not change.

## Done when

- The turns look right on film, before and after.
- A baby with a fruit, a wembit with a bun, and a ball going through a doorway have been looked at.
- All tests pass and a clean rebuild has no errors.
