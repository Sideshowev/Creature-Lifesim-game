# Report 0340: Eyes that look

1. **Done:**
   - `M_NewWembit_Eye`: `LookX` and `LookY` move the picture on the eye. The two
     glints move only 0.3 as far.
   - `SimWembitActor.cpp` and `.h`: `ShowEyesAndBreath` turns the eyes to what is
     looked at, less what the head has turned already, and adds small jumps.
2. **Not done:** nothing left out. The old look keeps its fixed eyes.
3. **Build:** full rebuild of the editor target passed (`build-logs/0340.txt`).
   125 warnings, all C4251.
4. **Tested:**
   - 287 tests run, 0 failed. No material failed to compile.
   - Eight wembits of all ages filmed close up at 4K, with the numbers logged.
     Above 0 the iris stands to the wembit's own left, as it should.
   - Not tested: that the eyes come before the head was not seen in a film of one
     single look, and the cost was not measured.
5. **Questions:** none.
