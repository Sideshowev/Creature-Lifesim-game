# 0303: hands on plants

The developer asked to close the last hand gaps, such as pushing a plant. A wembit that
pushed, pulled or hit a bush did so in the air, a good step away from it.

Change `SimGrowthActor.h/.cpp`, `SimWembitActor.h/.cpp` and `SimWembitAnim.h/.cpp`:

1. The plant says how it is drawn: crown, dense core, trunk and the stones at its foot.
   How plants look does not change.
2. A wembit steps in under the crown to the trunk, beside the stones, with its head out of
   the dense core. Its palms go on the trunk, or on the leaves if it is too big to get to the trunk.
3. Others are touched where the new bodies really are, as job 0200 did not measure that.

Nothing stretches or glides. Works for the old and the new bodies.

Done when: on film the palms are within 0.5 cm of the plant in every frame that they are
meant to be on it; all tests pass; a full rebuild passes.
