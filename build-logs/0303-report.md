# Job 0303: hands on plants

## Done

- `SimGrowthActor.h/.cpp`: `FindShape` gives the crown, core, trunk and stones of a plant as they
  are drawn. The look of plants is unchanged.
- `SimWembitActor.h/.cpp`: `FindPlantHold` picks where a wembit stands and where its hands go. It
  steps in to the trunk and beside the stones. The biggest ones cannot get under the crown and
  push up against the leaves.
- `SimWembitAnim.h/.cpp`: hands can lie below the middle of a thing. The new bodies have
  their own torso size, for the hands of others.

## Not done

- Leaves do not move when a plant is pushed.
- Another wembit's body is still a simple round shape for the hands.

## Build

A full rebuild passed. 125 warnings, all C4251 as before. Output in `0303.txt`.

## Tested

282 tests, 0 failed. The behavior checks were not run, as the simulation did not change. Filmed
and measured in every frame, from palm to surface, while the hands are meant to be on it:

- Plants, new bodies: push, pull and blow of grown ones and push of a baby, at the trunk: 0.3 cm at
  most. A very big one that pushes the leaves: middle 0.4 cm, but over 0.5 in 32 % of frames, up
  to 2.7 cm as its hands arrive. In the old look 1 % of frames.
- A child was called away before it got to its plant, so that was not seen.
- Balls and fruit, new bodies: 0.5 cm or less, but for a baby that pushes a ball (10 % of frames,
  0.6 at most).
- Still over 0.5 cm: another wembit. Push and pull: middle 0.65 to 0.84 cm, up to 1.9. A baby's
  blow: 2.5. Both are measured to the skin, below the fur. In the old look the blow at a fruit is 2 cm off.

## Questions

None.
