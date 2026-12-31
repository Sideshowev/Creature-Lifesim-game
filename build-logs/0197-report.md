# 0197 report: a better build for the wembit

1. **Done:**
   - `Content/Wembit/SK_Wembit.uasset`: head 13 % smaller, chest a fifth narrower
     towards the shoulders, legs and arms a quarter longer, a little neck. The
     height is as before. All bones moved along, and the two lighter versions and
     the shape for longer fur were made again.
   - `SimWembitAnim.cpp`: every bone but the hips takes its place from the model;
     before, the animations also put the finger roots 1.1 to 1.4 cm off. The
     measures of legs, belly, chin, lips, face and arms follow the new build.
   - `SimWembitActor.cpp`: another wembit's body is less wide to lean on.
2. **Not done:** arms still grow by up to a fifth, and shoulders still slide, to
   reach a thing. Legs do not bend at the knee, and a wembit glides up to a
   thing. The developer does not want any of that; it is the next job.
3. **Build:** clean rebuild, `Result: Succeeded`, 125 warnings, all C4251 as before.
4. **Tested:**
   - The model reads back 0.00000 cm off, 0 of 165 sampled weights changed.
   - Film of 22 actions, each with its own mood: feet on the ground. Earlier films
     showed a happy face at every action; that was the film, not the game.
   - Holding: palms never over 0.5 cm off, except a child that starts to eat
     (3.5 % of frames, up to 1.6 cm). All fingers right, also the two that sank in
     before. Wrists bend 55 degrees at most and never twist, but jump by up to 14
     degrees for a single frame now and then (4 before).
   - Pushing, pulling and hitting ball and fruit: on it, but in the last film one
     push of a ball stood wrong and missed by over 20 cm; in the film before it
     was right. On another wembit: push 21 %, pull 17 %, hit 75 % of frames off, by
     1.7 cm at most. Pushing plants still misses. The next job does all of this anew.
   - 281 tests, 0 failed. The behaviour checks were not run; the simulation did
     not change.
5. **Questions:** none.
