# Report 0339: Arms at rest

1. **Done:**
   - `SimWembitAnim.h`: `ArmsHang` and `ArmsBend` in `FWembitBuild`.
   - `SimWembitAnim.cpp`: arms with nothing to do come down by 27 degrees
     (russet) or 15 (cream), and the elbows bend by 28 or 22. It eases out with
     every act that uses the hands, and with running.
2. **Not done:** nothing left out.
3. **Build:** full rebuild of the editor target passed (`build-logs/0339.txt`).
   125 warnings, all C4251.
4. **Tested:**
   - 287 tests run, 0 failed.
   - Four wembits filmed with three amounts, and nine ordinary moments at 4K.
     The moments were filmed with 20 and 26 degrees for the cream one, before
     it was set lower.
   - Measured, from the middle of the body to the palm, in the model's own
     centimetres, for the cream one standing: middle value 12.7, and 8.5 for the
     lowest 2 in 100. Without the change it was 11.8 and 2.5.
   - Not tested: the forearms were not measured against the body. The behavior
     checks were not run, as only the drawing changed.
5. **Questions:** none.
