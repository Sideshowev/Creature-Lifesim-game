# 0342: Textured fur

The simulated hair looks grainy, differs from computer to computer and costs
the most time of all. The developer wants fur that looks good and is the same
everywhere; textures and tricks are welcome.

## Do

- Fur made of thin textured layers over the body, on the same bones, combed as
  the hair was. It follows the face, the coat's genes, age and fur length.
- No fur over the lips and the nose. Combed tufts that still show from afar.
- Simpler versions for farther away.
- It replaces the hair of the new look. `-HairFur` brings the hair back, to
  compare.
- The cream coat a little less bright, so that sunlight does not wash it out.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.cpp` and `.h`
- `CreaturesLifeSimGame/Content/Wembit/New/` (new: `*_Shell`, `*_Strokes`,
  `T_NewWembit_Strands`; changed: `MI_Cream_Skin`)

## Done when

- The build and all tests pass, and no material fails to compile.
- Side by side it looks better than the hair, and a crowd costs less time.
