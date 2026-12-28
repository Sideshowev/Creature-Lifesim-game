# Brief 0113: the Sennow's lamps

- **Status:** open
- **Branch:** `job/0113-sennow-lamps`
- **Depends on:** brief 0112
- **Unreal version:** 5.9

## Goal

"At dusk the older race's lamps still light by themselves, so the nursery is
never fully dark" (scope doc, Lore and names: Night). The simulation gives the
Cradle and the Works light of their own. Nothing in the picture shows it.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new `SimLampActor.h`
and `SimLampActor.cpp`; `SimGameMode.cpp`. Also `build-logs/0113.txt`,
`build-logs/0113.png` and `build-logs/0113-report.md`.

## What to build

1. Each area whose `Setup.Lamp` is over 0 has two lamps, at its north-west and
   south-east corners: a thin post with a glowing ball on it and a warm light.
2. A lamp follows the world's own light: it is out while the sky lights its area
   and comes up as the light goes. Its strength is what
   `Setup.Lamp` gives over the sky's light there, so the lamps of the Works, which is
   nearly closed to the sky, only dim by day.
3. How strong it is follows `Setup.Lamp`.
4. It shows whatever world is in play, also after another one is opened.

## Do not

- No change to the simulation. The lamps are not objects in it: wembits do not
  see them as things, and walk through a post. That is why they stand in corners.
- No new assets. The post and ball are engine shapes, until there is art.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] Pictures at noon, dusk and midnight: the Cradle's lamps are out at noon and
      lit at midnight, and wembits near them can be made out.

## Notes for the reviewer

- Night should still look like night on the Terraces, which have no lamps.
