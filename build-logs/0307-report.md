# Job 0307: pale fur by lamplight

## Done

- `SimWembitActor.cpp`: with the new look on, fur takes in the light around it evenly from 64 directions
  (`r.HairStrands.SkyLighting.IntegrationType` 1 and `r.HairStrands.SkyLighting.SampleCount` 64). Pale fur
  is a clean, warm cream at night, where it was dark and full of sparks.

## Not done

- A little fine grain is left close up at night. 128 directions take it away, but cost twice as much.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0307.txt`.

## Tested

- 287 tests, 0 failed. The behavior checks were not run, as the simulation did not change.
- Filmed by day from two sides, by lamplight and at night. By day and by lamplight no pale fur is burned out:
  the brightest hundredth is at 221 of 255 or below.
- Time for one frame at night with four wembits close up, on an RTX 5090: 7.0 ms before, 8.2 ms now, and
  6.7 ms with no light of this kind at all.

## Questions

- A weaker graphics card pays more for this. The number of directions could go into the quality settings.
