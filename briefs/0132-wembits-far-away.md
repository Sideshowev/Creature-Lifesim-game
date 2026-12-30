# Brief 0132: lighter wembits far away

- **Status:** open
- **Branch:** `job/0132-wembits-far-away`
- **Depends on:** brief 0131
- **Unreal version:** 5.9

## Goal

A valley full of wembits stays fast, also on a weaker PC. The wembit model has
168,000 points, and it used all of them even as a speck in the distance.

## Files

- `CreaturesLifeSimGame/Tools/wembit_far.py`, new.
- `build-logs/0132-report.md`.

## What to build

- A script for the Unreal editor that gives the wembit model two lighter versions.
  Fewer hairs, each one larger, and a simpler body and face. The full model stays as
  it is for close by.
- The model itself is not in the repository, so the script is what is shared.

## Done when

- The frame time with more than 30 wembits is measured before and after.
- Pictures show the three versions from the same place.
