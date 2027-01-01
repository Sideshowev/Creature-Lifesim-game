# Report 0349: Fur baked from the Blender model

1. **Done:**
   - `T_*_Skin`: the light and shade between the hairs of the Blender model, from
     26 even-light renders for each coat. It is weaker on pale fur, where the
     full strength looked dirty, and fades out at the seams of the picture.
   - `MI_*_Shell`: the painted locks of 0346 show less strongly over it.
2. **Not done:** no relief map for the light (a normal map). One small flat spot is
   left on the cream one's side.
3. **Build:** full rebuild of the editor target passed (`build-logs/0349.txt`).
   125 warnings, all C4251.
4. **Tested:** 287 tests run, 0 failed. No material failed to compile. Filmed close
   up by day, and from farther off by evening sun and by lamp. Frame time not
   measured again: only pictures and one number changed.
5. **Questions:** none. For the world's side: beside the Blender model the
   biggest gap left is the valley's daylight (see job 0350).
