# Job 0330: old wembits turn a warm silver

## Done

- `SimWembitActor.cpp`: `FurGrayWhenOld` 0.62 (russet) and 0.5 (cream), `SkinGrayWhenOld` 0.92 for skin and eyelids.
  Before, all had 0.75.
- `M_NewWembit_Skin`: pale parts turn gray in full, the dark coat 68 % of that, the pink nose 35 %.

## Not done

- A faint yellow is left under the chin of the old ones.
- The antenna balls of an old cream one are almost white.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0330.txt`.

## Tested

- 287 tests, 0 failed.
- Close pictures at 1920 x 1080 of a baby, a child, a grown one and an old one of both coats, in daylight. Babies,
  children and grown ones look as before.
- Not looked at: old ones in lamplight, and old ones with a very dark coat.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
