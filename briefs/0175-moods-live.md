# 0175: The moods hold in live play

Status: ready
Branch: job/0175-moods-live
Depends on: 0174
Unreal version: 5.9

## Goal

A hungry or bored wembit shows it for long enough to be read, and not for a moment at every short stop.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.cpp`

## What to build

1. The body shows hunger, boredom, sleepiness and pain only once the wembit has stood for half a second.
2. While it is hungry or bored, three to seven seconds go by between two small acts (washing, scratching, sniffing,
   stretching), so that the mood shows in between.
3. The simulation does not change.

## Done when

- A grown hungry wembit has been filmed live, rubbing its belly.
- How long the hungry and bored poses last on screen has been measured before and after.
- All tests pass and a clean rebuild has no errors.
