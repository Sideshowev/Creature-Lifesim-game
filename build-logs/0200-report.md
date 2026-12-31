# Job 0200: the new wembits, beside the old one

## Done

Start the game with `-NewWembits` to see them. Without it nothing changes.

- `Content/Wembit/New`: `Russet` and `Cream`, each with its body and skeleton (52 joints,
  the same names as before), skin and eye pictures, materials, ten mood animations and
  real fur (a groom with its binding). The moods are those of the old wembit, carried
  over as turns of the joints. The eyelids are new.
- `SimWembitAnim.h/.cpp`: the measures of the body are now a set, `FWembitBuild`, one for
  each body. Those of the old wembit are the same numbers as before. A hand closes from
  flat, since the new ones rest with their fingers bent. Short legs step and hop lower.
- `SimWembitActor.h/.cpp`: loads one body or two, chooses by coat colors, marking color
  and build (genes that exist already), and puts the fur on. Fur shows up to 30 m off;
  farther away the painted skin shows.
- `CreaturesLifeSimGame.uproject`: the engine's own plugin `HairStrands` is on.
  `CreaturesLifeSimGame.Build.cs`: `HairStrandsCore` added.
- With the new wembits, `r.HairStrands.SkyLighting.IntegrationType` is set to 0. With the
  engine's usual value fur in the shade was nearly black beside skin that was not.

## Not done

- The new bodies have no mouth or brow shapes yet, so a mood shows in the eyelids, ears,
  head and body only. Fur length, ear size and tail do not follow the genes yet beyond
  what the joints do, and the coat has its painted colors only. Old age does not gray them.
- No simpler versions of the bodies or fur for far away.

## Build

The build command and a full rebuild passed. 125 warnings, all C4251 as before.
Output in `0200.txt`.

## Tested

- 281 simulation tests, 0 failed.
- Without the switch: nine ordinary moments filmed; the wembits look as before.
- With it: the same nine moments, and close films of walking, carrying and eating.
  Both variations stand, walk, trot, wave, sit, sleep, blink, carry and eat. Palms lie
  on the fruit by eye; the gap was not measured for the new bodies.
- Speed in those nine moments on an RTX 5090 at 1280 x 720 with nine living wembits:
  4.5 ms for a frame with the old one, 5.8 ms with the new. Slower cards not tested.

## Questions

- Seen and still open: pale fur sparkles in the shade and in lamplight, and loses its
  detail in strong light; closed lids are a little pale.
