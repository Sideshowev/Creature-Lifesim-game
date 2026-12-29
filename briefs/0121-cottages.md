# Brief 0121: cottages

- **Status:** open
- **Branch:** `job/0121-cottages`
- **Depends on:** brief 0120
- **Unreal version:** 5.9

## Goal

The three cottage plots get walls and roofs. From the meadow a cottage is
whole. When the camera comes near, the roof and the walls in the way fade out,
so the wembits inside can be watched. The developer chose this.

## Files

In `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new
`SimCottageActor.h/.cpp`; `SimGameMode.cpp`, `SimValleyActor.h/.cpp`. New
`CreaturesLifeSimGame/Content/World/M_FadingShape.uasset`. Also
`build-logs/0121.txt`, `.png` and `-report.md`.

## What to build

- Plain boxes: stone base, plaster walls, timber frame, thatched roof,
  chimney, windows that glow when the lamps are lit, and an open doorway where
  the simulation has one.
- A cottage opens when the camera is within 16 metres and closes beyond 18.
  The stone base always stays.
- A material with a colour, a glow and a fade.

## Do not

- No change to the simulation or the save.

## Done when

- [ ] Whole from the meadow, open from near by, on whichever side the camera is.
- [ ] The Unreal build ends with `Result: Succeeded`, with no new kind of
      warning, and `run-tests.ps1` passes.
