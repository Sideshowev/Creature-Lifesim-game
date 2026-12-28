# Brief 0106: day and night

- **Status:** open
- **Branch:** `job/0106-day-and-night`
- **Depends on:** brief 0105
- **Unreal version:** 5.9

## Goal

The valley has a sky, and the sun crosses it once in each day of the world. The
length of a day and how light it is come from the simulation (scope doc,
Step 9: Day and night). Until now the light stood still and the sky was black.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`.

| File | New or existing | What goes in it |
|---|---|---|
| `SimSkyActor.h`, `SimSkyActor.cpp` | new | Sun, moon, sky, haze and exposure |
| `SimGameMode.cpp` | existing | Starts the sky in place of its own sun and sky light |

Also `build-logs/0106.txt`, `build-logs/0106.png` and `build-logs/0106-report.md`.

## What to build

`ASimSkyActor`, an actor with these components: a directional light for the
sun, one for the moon, `USkyAtmosphereComponent`, `USkyLightComponent` with real
time capture, `UExponentialHeightFogComponent`, and an unbound
`UPostProcessComponent` that sets how far the exposure may adapt.
`void SetValley(ASimValleyActor* InValley)` tells it whose clock to follow.

In every frame it reads the world's seconds, `GetRules().DayLengthSeconds` and
`GetDaylight()`.

1. The part of the day is the seconds divided by the day length, without the
   whole days. 0 is sunrise, 0.25 noon, 0.5 sunset, 0.75 midnight. With a day
   length of 0 it is always noon.
2. The sun rises on the +X side, stands 60 degrees high at noon and sets on the
   -X side. Its strength follows `GetDaylight()`.
3. The moon stands on the other side from the sun, and is already up at dusk.
   Its strength is what daylight leaves. It also lights the night sky. A night is dark and blue, but the wembits can still be seen.
4. The sky keeps no time of its own, so a pause stops it and an opened world
   shows its own hour.

## Do not

- No change to the simulation. No clock on the screen, no way to change the time.
- No lamps yet, no clouds, stars, weather or seasons, no assets, no engine settings.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] Pictures at sunrise, noon, sunset and midnight: each looks like its hour,
      and the wembits can be made out in all four.
- [ ] The sun stands still while the game is paused.

## Notes for the reviewer

- Two directional lights: the sun must have the higher `ForwardShadingPriority`,
  or Unreal writes a warning on the screen.
- The light of the world and the light on the screen must agree: creatures tire
  by the world's.