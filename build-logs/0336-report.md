# Report 0336: Pale fur by lamplight

1. **Done:**
   - `M_NewWembit_Fur`: new setting `Paler`. Pale colors lose some of their
     saturation; dark fur is left alone.
   - `SimWembitActor.cpp/.h`: `LightFur` sets it by the daylight, from 0 by full
     day to 0.55 at night (`FurPalerAtNight`).
   - This also takes away the orange of pale fur near a lit cottage at night,
     which report 0335 left open.
2. **Not done:** the eyelids were not changed; by lamplight they are still a
   little grayer than the fur around them.
3. **Build:** full rebuild of the editor target passed (`build-logs/0336.txt`).
   125 warnings, all C4251.
4. **Tested:**
   - 287 tests run, 0 failed.
   - Filmed at 4K: four wembits indoors at night with the setting at 0, 0.35 and
     0.7, by a cottage at night, a sleeper and a russet one by lamplight, and
     the valley by day. No material failed to compile.
   - Tried and left out, as each made the coats grainier or grayer: the engine's
     two other ways to light hair, its screen-traced shadows (also without
     jitter), and less of the fur's own light by day.
   - Not tested: the standalone game was not packed again. The behavior checks
     were not run, as only the drawing changed.
5. **Questions:** none.
