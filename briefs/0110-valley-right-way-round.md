# Brief 0110: the valley the right way round

- **Status:** open
- **Branch:** `job/0110-valley-right-way-round`
- **Depends on:** brief 0109
- **Unreal version:** 5.9

## Goal

The valley is drawn as a mirror image: looking north, the Terraces are on the
left, though they are east of the Cradle (report 0102, question 1). The
developer has approved turning it round, before any scenery is made.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`:
`SimValleyActor.h`, `SimValleyActor.cpp`, `SimPlayerController.cpp`,
`SimSkyActor.cpp`, `SimGameMode.cpp`. Also `build-logs/0110.txt` and
`build-logs/0110-report.md`.

## What to build

The simulation's X is east and its Y is north. Unreal's axes are left-handed,
so north becomes Unreal's -Y.

1. `ToUnreal` gives `-Place.Y * 100.0` for Y, and `ToSim` gives
   `-Place.Y / 100.0`.
2. New in `ASimValleyActor`: `static double ToYaw(double Facing);`, a facing of
   the simulation in radians as an Unreal yaw in degrees, with its sign turned.
   Used for bodies, noses and objects.
3. `KeepFollowing` works out `Ahead` from `ToYaw`.
4. The sun and moon change the sign of Y, so that each stands over the same side
   of the valley as before: the sun in the south at noon.
5. The camera starts south of the Cradle, looking north: Y is `+1200`.

## Do not

- No change to the simulation, or to saved worlds.
- No other place changes a sign. Everything else goes through these functions.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] In the game, from the starting camera, the Terraces are on the right of
      the Cradle and the Works are beyond it.
- [ ] A point on the screen turned into a place in the simulation and back comes
      out where it was.
- [ ] The camera follows from behind a wembit, with its nose pointing away.

## Notes for the reviewer

- A sign left out shows as noses that point the wrong way, or a hand that moves
  against the mouse.
