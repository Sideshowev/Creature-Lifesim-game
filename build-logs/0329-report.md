# Job 0329: pale faces stay warm under a dark coat

## Done

- `M_NewWembit_Fur`, `M_NewWembit_Skin`: `PaleTint` for the pale parts, used where `PaleMarks` is on, so only on the
  russet one.
- `SimWembitActor.cpp`: `PalePartsDarken` 0.35: the pale parts take that share of the color of the coat.

## Not done

- The pale tips and lines of the russet one follow the same rule and stay lighter on a dark coat too.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0329.txt`.

## Tested

- 287 tests, 0 failed.
- The film of nine ordinary moments at 3840 x 2160, before and after, for three dark ones in lamplight and in the
  shade by day: face and belly are cream and gold now, and no longer olive.
- Close pictures of a russet and a cream one with ordinary coats: no difference seen.
- Old, gray ones were not looked at.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
