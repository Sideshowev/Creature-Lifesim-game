# 0198: bodies that reach, and nothing that stretches

The developer: "limbs magically extend to grab and touch things" and the body is
"weirdly rigid". And: no part of a body may extend; proportions, bones and proper
animation are fine, shortcuts are not.

1. No bone ever leaves its place in the body. Joints turn, and that is all. Only the
   hips move, over the legs. No arm grows, no shoulder and no knuckle slides.
2. What is out of reach the body reaches: it walks up on its own feet, bends its
   knees, folds at hips and back, and turns the shoulder of a single hand ahead. The
   body has weight and takes its time. What it cannot reach it leaves alone.
3. Legs with knees. A foot that is down stays where it is on the ground until it is
   lifted, also in a turn, aside, backwards and when it stops.
4. Standing, it rests on one leg and then on the other, each in its own rhythm.
5. Food is held under the chin, so that the face shows.

Files: `SimWembitAnim.h/.cpp`, `SimWembitActor.h/.cpp`. The simulation does not change.

Done when: in every frame of the films of carrying, eating, pushing, pulling and
hitting no bone but the hips is off its place by more than 0.001 cm; a foot that is
down moves less than 5 cm a second in the middle of all frames; palms on carried
things are no worse than in 0197 by more than a tenth of a centimetre; all tests
pass; a clean rebuild has no new warnings.
