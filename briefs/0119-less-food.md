# Brief 0119: less food in a new world

- **Status:** open
- **Branch:** `job/0119-less-food`
- **Depends on:** brief 0118
- **Unreal version:** 5.9

## Goal

The developer finds food a little too abundant. A new world starts with 18
fruit plants, and with seven wembits about 55 pieces of food lie about.

## Files

`CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimValleyActor.cpp`. Also
`build-logs/0119.txt`, `build-logs/0119.png` and `build-logs/0119-report.md`.

## What to build

A new world gets five extra plants instead of nine: fourteen in all. Twelve was tried
first and was too few for sixteen wembits over 24 hours.

## Do not

- No change to the simulation, its test valley or the save. Worlds already
  saved keep the plants they have.

## Done when

- [ ] A small family and one of sixteen stay healthy for 24 hours of play with
      nobody helping.
- [ ] A new world in the game has fourteen plants.
- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings, and
      `run-tests.ps1` still passes.
