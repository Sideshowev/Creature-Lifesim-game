# Report 0341: Less grain on the face

1. **Done:** `M_NewWembit_Fur`: `ShortFill` (3) and `ShortLength` (0.5 cm). Hairs
   shorter than that get up to four times the light of their own.
2. **Not done:** the dashes are fainter, not gone. Hard-edged shadows on pale fur
   and jagged outlines are as before.
3. **Build:** full rebuild of the editor target passed (`build-logs/0341.txt`).
   125 warnings, all C4251.
4. **Tested:**
   - 287 tests run, 0 failed. No material failed to compile.
   - Filmed at 4K in one frozen pose with four amounts, before the final amount
     was set, and nine ordinary moments with it.
   - Tried without success: the shadow and scattering settings of the hair, and
     the scatter, roughness and shine of the material.
5. **Questions:** none. The developer wants fur that looks the same on every PC,
   so job 0342 tries textured layers instead of hair.
