# 0197: a better build for the wembit

The developer said that something about the wembits still feels off, and that
their proportions may change a bit. They look like a person in a mascot suit:
the head is nearly half of the height and sits on the body like a helmet, the
chest is as wide as the hips, and the arms and legs are stumps.

## The work

1. The model: head 13 % smaller, chest a fifth narrower towards the shoulders,
   legs and arms a quarter longer, a little room for a neck. The same height as
   before, and the same face, fur and colours. Skin, fur, bones and the lighter
   versions for far away all move together.
2. The animations keep their turns. Every bone takes its place from the model,
   except the hips, which keep the way they move.
3. The measures of the body in `SimWembitAnim.cpp` follow the new build: legs,
   belly, chin, lips, face, and how far the arms stretch.

Only the wembit model, `SimWembitAnim.cpp` and the body measure in
`SimWembitActor.cpp` change. The simulation does not.

## Done when

- The model reads back exactly as it was worked out, with its weights and face
  shapes unchanged.
- The feet stand on the ground in a film of every action, each with its mood.
- The checks of holding and pushing (0190, 0192, 0195) are no worse than before.
- All tests pass, and a clean rebuild has no new warnings.
