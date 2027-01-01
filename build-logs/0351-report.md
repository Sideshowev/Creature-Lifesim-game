# 0351 report: the side-view world, in gray

1. **Done:** `SimSideWorld.h` and `.cpp`: 35 areas on three levels, 192 metres wide:
   nine places and seven stairs. `SimSideWorldTests.cpp`: five tests. Brains, senses and walking
   are unchanged, and so is the open valley.
2. **Not done:** gates that open the world bit by bit, the raft, lifts, healing
   plants, art, anything in Unreal.
3. **Build:** `run-tests.ps1`, passed: 292 tests, 0 failed (`0351.txt`). The
   game itself was not built: nothing in Unreal uses the new world yet.
4. **Tested:** 12 worlds of 16 wembits for 24 hours each, with a Snaggle, by a
   program outside the repo.

   | Food | Alive after a day | Reached the Tangle |
   |---|---|---|
   | Most near home (18 plants, 2 machines) | 192 of 192 | 47 |
   | Most far away (17 plants, 1 machine) | 121 of 192 | 156 |
   | In between (20 plants, 1 machine), kept | 190 of 192 | 158 |

   Each wembit saw 9.1 of the 10 kinds of place (stairs are counted as one). 101
   went into the den. Nobody was killed by the Snaggle.
   The treetops were reached by 190 of 192, but got only 1.4 % of the time.
5. **Questions:** the treetops need a better reason to stay. With 8 wembits the
   kept version was not measured. Nothing longer than a day was measured, so
   nothing is known about families and generations here.
