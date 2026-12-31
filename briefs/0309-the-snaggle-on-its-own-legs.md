# 0309: the Snaggle on its own legs

The rule of the developer: no part of a body ever stretches, slides or glides. Only joints turn. The wembits
keep to it since 0198. The Snaggle does not: to lift a paw its whole leg slides up out of the body (by as much
as 15.6 cm), its body swells by 13 % when it warns, and its paws slide while it walks and turns.

- `Content/Snaggle/SK_Snaggle`: real legs. A thigh, a shin and a paw for each, joined to the chest and the
  pelvis, with the knee inside the body, so that its shape does not change. They replace `leg_*` and `foot_*`.
- `SimSnaggleAnim`: every leg reaches for the place of its paw by bending at the hip and the knee. The body comes
  down before a leg gets too long. Nothing is moved or made bigger any more, except by its breath.
- `SimSnaggleActor`: a paw on the ground stays there until it takes a step.
- It eats and takes things with its mouth at the thing (`SimSnaggle.cpp`: it walks up to a fruit as far as it
  walks up to an egg).

It gets no bolder and hurts no more than before.

Done when: measured in every frame, no bone leaves its place and a standing paw does not slide; all tests, the
behavior checks and a full rebuild pass.
