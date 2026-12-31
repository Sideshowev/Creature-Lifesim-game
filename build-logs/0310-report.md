# Job 0310: markings and eyes by the genes

## Done

- `M_NewWembit_Fur`, `M_NewWembit_Skin`: `Mark`, `MarkStrength` and `PaleMarks`. The markings are picked out by
  the color they were painted in: green on the cream body, pale on the russet one.
- `M_NewWembit_Eye`: `Eye` and `EyeStrength`, for the iris only.
- `MI_Russet_Fur`, `MI_Russet_Skin`, `MI_Cream_Fur`, `MI_Cream_Skin`: `PaleMarks`.
- `SimWembitActor.cpp`: `DressFur` sets them from the genes. `BodyOf` compares hues round the color wheel, so that
  a marking of a pinkish red (hue 0.95) counts as near to the russet one's (0.05). Some wembits get the other body
  through this.

## Not done

- `MarkingAmount` only makes the markings of the cream body fade. More than the drawn ones do not appear, as the
  old look has it.
- The russet body's markings change very little (11 %). Its face and its belly are part of them, and a stronger
  tint made the dark starter's face mint green.
- The balls on the feelers of the russet body stay brown.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0310.txt`.

## Tested

- 287 tests, 0 failed.
- Ten wembits side by side with other genes: green, blue and golden markings on the cream body, and green, blue and
  violet eyes on the russet one, are plain to see. The four starters by day and by lamplight look right.
- The behavior checks were not run. Nothing in the simulation changed.
- That a wembit with the drawn genes looks as before follows from the formula (a strength of 0 gives the painted
  color). It was not compared picture by picture.
- The changed files were searched for user names and folder paths: none.
- Not measured: what it costs in speed.

## Questions

- None.
