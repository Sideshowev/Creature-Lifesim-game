# 0166: sharing a meal, and slapped awake

Status: done
Branch: job/0166-sharing-a-meal
Depends on: 0165
Unreal version: 5.9

## Goal

What 0165 left open at a meal looks right: two at one fruit, a bun, food snatched by the Snaggle. And a sleeping Snaggle that is slapped gets up before it runs.

## Files

- `Source/CreaturesLifeSimGame`: `SimWembitActor.cpp`, `SimWembitAnim`, `SimSnaggleActor.cpp`
- `Source/SimCore`: `SimSnaggle.cpp`, `SimWorld.h`, `SimSaveFields.h`
- `Source/SimCoreTests/SimSnaggleTests.cpp`

## What to build

- Two at the same food leave it on the ground between them and bend down to it.
- A Snaggle that wakes stays where it is for half a second before it walks.

## Done when

- All four are seen in the game. Tests, behaviour checks and a clean rebuild pass.
