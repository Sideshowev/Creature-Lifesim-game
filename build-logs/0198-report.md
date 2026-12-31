# 0198 report: bodies that reach, and nothing that stretches

1. **Done:**
   - `SimWembitAnim.h/.cpp`: arms keep their length; shoulders and knuckles no longer
     slide. The body folds at hips and back, bends its knees and turns the shoulder of
     a single hand ahead to reach a thing, and takes its time for it. Legs have knees
     and are set to where the feet are. A blow turned the wrong shoulder ahead; mended.
     Standing it shifts its weight from leg to leg. Food is held under the chin.
   - `SimWembitActor.h/.cpp`: a foot that is down stays where it is until it is lifted,
     also in turns and small steps. A wembit walks up before its hands go out, and
     lets a push, pull or blow be if it cannot get there. From one push to the next the
     hands travel instead of jumping. Each wembit has its own rhythm.
2. **Not done:** pushing plants is still mime, as plants have no surface to touch. The
   Snaggle was not looked at. Speed with many wembits was not measured.
3. **Build:** clean rebuild, `Result: Succeeded`, 125 warnings, all C4251 as before.
4. **Tested:** 281 tests, 0 failed. Films, measured in every frame:
   - Bones off their place (hips and eyelids left out): 0.0000 cm in all frames of
     carrying, eating, pushing, pulling and hitting.
   - A foot that is down while the body walks: median 0 to 5.8 cm a second (21 to 44
     before). The 5.8, with a big ball and in 31 frames only, is over the 5 of the brief.
   - Palms on carried things: over 0.5 cm in 0 to 0.3 % of frames. Eating: right hand
     2 % (grown) and 19 % (child), by 0.13 cm at most.
   - Pull ball and baby's push: 0 % off. Push and pull fruit: 1 to 2 %. Push ball: 14 %
     (grown) and 43 % (child), up to 10 cm while the ball changes place between two
     pushes. Another wembit: push 38 %, pull 44 %. Blows: ball 8 %, fruit and another
     wembit 100 % (middle 1.6 to 1.75 cm). The baby's blow at a wembit never landed.
   - Worse than before: index, middle and ring finger hover or sink in by about 1 to
     1.5 cm on food and big things, as the hand no longer changes shape. Wrists still
     jump now and then for a single frame, by up to 33 degrees.
   - 22 single actions, and walking, running, standing and turning from the side, were
     looked at before the last two mends (waiting to arrive, hips not too low).
   - The behaviour checks were not run; the simulation did not change.
5. **Questions:** none.
