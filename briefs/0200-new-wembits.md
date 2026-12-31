# 0200: the new wembits, beside the old one

The developer chose two drawings on Dec 30, `russet` and `cream`, as two variations of
the wembit, and asked for real fur. Both are now modelled in Blender, each with a
skeleton whose joints have the names that the game's animation looks up.

Put both in the game, in `Content/Wembit/New`, beside the old model:

- body, skin and eye pictures, materials, the ten mood animations, and fur as a groom;
- which of the two a creature is comes from the genes it has already (coat color and
  build), so babies take after their parents. No new gene, nothing new in a save;
- the measures that `SimWembitAnim` has for one body (hips, legs, palms, mouth, belly,
  fingers) become a set for each body;
- the game shows them only when started with `-NewWembits`. Without it nothing changes.
  The old wembit stays until the new ones do everything as well as it does.

Real fur needs the engine's own plugin `HairStrands`. It is switched on in the
`.uproject`, and `HairStrandsCore` is added to the module. Nothing is downloaded. While
the new wembits show, the engine setting `r.HairStrands.SkyLighting.IntegrationType` is 0,
so that fur in the shade does not go black.

Rules that hold: only joints turn, nothing stretches or slides; soft light.

Files: `CreaturesLifeSimGame.uproject`, `CreaturesLifeSimGame.Build.cs`,
`SimWembitAnim.h/.cpp`, `SimWembitActor.h/.cpp`, `Content/Wembit/New`.

Done when: the game builds; all tests pass; without the switch the wembits look and move
as before; with it both variations stand, walk, blink and show their moods in the
valley, and the pictures of that have been looked at.
