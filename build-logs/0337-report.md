# Report 0337: Ears, feelers and tail that swing

1. **Done:**
   - `SimWembitActor.cpp/.h`: `SwingSoftParts` moves five weights on springs, one
     for each ear, each feeler and the tail, from where the head and the hips are
     on screen, and gives the pose the angles.
   - `SimWembitAnim.cpp/.h`: `Swing` turns the joints of those parts. `Trail` and
     `Flop` are gone. The tail's own wag with the steps stays.
2. **Not done:** the back and the neck have no spring of their own.
3. **Build:** full rebuild of the editor target passed (`build-logs/0337.txt`).
   125 warnings, all C4251.
4. **Tested:**
   - 287 tests run, 0 failed.
   - Measured at 30 pictures a second, middle value in degrees for ear, feeler
     and tail. New look: standing 0.5, 1.0, 0.1; walking 3.1, 3.9, 2.4; running
     3.6, 6.2, 3.6; lying 0. Old look: standing 0.4, 1.2, 0.1; walking 3.5, 4.6,
     4.4; running 4.7, 7.2, 6.3. The largest was 28.6. The high values are partly
     from the test itself, which runs time fast to find a wembit that walks.
   - Seen in rows of pictures 0.1 seconds apart, of walking and turning.
   - Not tested: whether an ear that swings far goes into the head or the
     shoulder was not measured. The cost of this for each wembit was not
     measured. The behavior checks were not run, as only the drawing changed.
5. **Questions:** none.
