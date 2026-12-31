# Report 0335: The stalk stays out of the face

1. **Done:**
   - `SimGrowthActor.cpp`: a fruit that is held, eaten where it lies, or carried
     in the Snaggle's jaws tips smoothly until its stalk points away from the
     one that has it. The leaf hangs down from a held fruit and lies to the side
     of one on the ground. Let go, it stays as it lies.
   - `SimShownThing.h`: a comment now says that `Rolled` is used for this too.
2. **Not done:**
   - The fault this job set out to look for: at night, pale fur on the side away
     from a lamp glows orange. It comes from the engine's ambient light on hair.
     Its screen-traced shadows (`r.HairStrands.SkyLighting.ScreenTraceOcclusion`)
     take the glow away, but leave dark speckles at 4K, by lamplight and by day
     too. Nothing was changed; the glow is still there.
   - How far fingers hover over what they hold: not visible in close pictures at
     4K, so left alone.
3. **Build:** full rebuild of the editor target passed (`build-logs/0335.txt`).
   125 warnings, all C4251.
4. **Tested:**
   - 287 tests run, 0 failed.
   - Filmed at 4K before and after. Before: the leaf stuck out of the chin of one
     that held a fruit and out of the snout of one that bit one on the ground.
     After: neither, in the pictures taken of both.
   - The standalone game from job 0332 was started and closed twice: it saves its
     world on closing, and the second start goes on with it. That world held
     only eggs, no grown wembits.
   - Not tested: a fruit in the Snaggle's jaws was not seen. The behavior checks
     were not run, as only the drawing changed.
5. **Questions:** none.
