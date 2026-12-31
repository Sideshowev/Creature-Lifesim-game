# Report 0338: Weight in the body

1. **Done:**
   - `SimWembitActor.cpp/.h`: a sixth spring, for the upper body on the hips.
   - `SimWembitAnim.cpp/.h`: the back and chest turn by it, and the head half
     back, so that it stays more level. The shoulders take 34 % of a look to the
     side, at most 22 degrees; neck and head turn that much less.
2. **Not done:** nothing left out.
3. **Build:** full rebuild of the editor target passed (`build-logs/0338.txt`).
   125 warnings, all C4251.
4. **Tested:**
   - 287 tests run, 0 failed.
   - Measured at 30 pictures a second, new look, the swing of the upper body in
     degrees, middle value and highest: standing 0.0 and 11.1, walking 1.3 and
     12.0, running 2.6 and 12.0, lying 0.0 and 5.1. After that the shoulders were
     also kept still in a hug and while it grooms; this was not measured again.
   - Nine ordinary moments looked at in 4K pictures: nothing out of place seen.
   - Not tested: the gap of hands on their hold was not measured again. The old
     look was built but not filmed with this. The behavior checks were not run,
     as only the drawing changed.
5. **Questions:** none.
