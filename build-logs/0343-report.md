# Report 0343: The same wembit on every computer

1. **Done:**
   - `SimWembitActor.cpp`: the new look sets `r.SkeletalMeshLODBias` to 0, and the
     simpler versions of skin and fur take over at 0.45, 0.14 and 0.07 of the
     height of the screen.
   - `SK_*_Shell`: the simpler versions have 10 layers of 10,000 triangles (was
     5,000) and 6 layers of 5,000 (was 5 of 2,200).
2. **Not done:** at Low the engine draws no shadows at all, so wembits seem to
   float there. That is a setting for the whole game and was left alone.
3. **Build:** full rebuild of the editor target passed (`build-logs/0343.txt`).
   125 warnings, all C4251.
4. **Tested:**
   - 287 tests run, 0 failed.
   - 24 wembits seen from 2 m at Epic, Medium and Low, before and after: the
     angular outlines, hard face edges and dotted eyelids are gone.
   - Time for a frame at 1440p, 24 wembits, RTX 5090: Epic 5.6, 6.9, 6.6 and
     6.4 ms from 2, 4, 6 and 10 m (0342: 5.1, 6.4, 6.4 and 6.2 ms, so this is
     slightly slower). From 2 m Medium 5.9 and Low 4.3 ms (before 5.3 and 4.2).
   - Only the settings of slower computers were tried, not a slower computer.
5. **Questions:** none.
