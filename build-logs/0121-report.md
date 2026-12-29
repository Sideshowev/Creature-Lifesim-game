# Report 0121: cottages

## Done

- `SimCottageActor.h/.cpp`: builds the cottages from the simulation's areas and
  doorways, and fades them. The local model wrote the first version. Claude
  corrected how doorways are found, the roof, and which walls fade.
- `M_FadingShape`: the material, made with a script in the Unreal editor.
- `SimValleyActor.h/.cpp`: a count of worlds shown, so that cottages are built
  again when another world opens.
- `SimGameMode.cpp`: puts the cottages in the level.

## Not done

- Everything is still a plain box. No doors that open, no furniture.

## Build

`Rebuild.bat`: `Result: Succeeded`. 102 warnings, all C4251, as in job 0120.

## Tested

- `run-tests.ps1`: 226 run, 0 failed.
- In the game, `0121.png`: the first view at dawn, cottages whole at noon, the
  nursery halfway through fading, and glowing windows at midnight. An earlier
  run showed the nursery fully open from the north-east. All six wembits were
  living at 2.75 hours. One frame took 4.0 ms with six wembits.
- Not tested: switching to another world while playing, a camera inside a
  cottage, and a person flying about with a real mouse.

## For you to try

Fly toward a cottage and away again, and round it.

## Questions

None.
