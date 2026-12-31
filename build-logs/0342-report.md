# Report 0342: Textured fur

1. **Done:**
   - `SK_Russet_Shell`, `SK_Cream_Shell`: 20 layers (about 205,000 triangles),
     and versions with 10 and 5 layers for farther away.
   - `M_NewWembit_Shell` with an instance for each coat, `T_NewWembit_Strands`
     (tips of hairs) and `T_*_Strokes` (combed tufts).
   - `SimWembitActor`: the fur is these layers or, with `-HairFur`, the hair. The
     hair is not loaded otherwise.
   - `MI_Cream_Skin`: a little darker.
2. **Not done:** the hair plugin and the hair files are still in the project.
   Fur length by gene is wired up but was not looked at.
3. **Build:** full rebuild of the editor target passed (`build-logs/0342.txt`).
   125 warnings, all C4251.
4. **Tested:**
   - 287 tests run, 0 failed, before a last change to one line of the material
     (weaker strokes on the face). After it the game was filmed again, and no
     material failed to compile.
   - 24 wembits at 1440p seen from 2, 4, 6 and 10 m: 5.1, 6.4, 6.4 and 6.2 ms a
     frame. With hair 12.5, 11.0, 9.3 and 8.4 ms. RTX 5090; no slower card was
     tried. The simpler versions saved little here, and it was not checked at
     what distance they take over.
   - Filmed close up and in nine ordinary moments at 4K, by day, by lamp and by
     night.
5. **Questions:** none.
