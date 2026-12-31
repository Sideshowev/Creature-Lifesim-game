# 0337: Ears, feelers and tail that swing

The developer finds the bodies "weirdly rigid". Ears, feelers and tail only
follow the turning of the whole body, eased in and out. When the head turns,
nods or stops, nothing swings after it.

## Do

- Give each ear, each feeler and the tail a weight on a spring at its tip. It
  is driven by how the head or the hips really move on screen.
- Show only the angle of that at the joints. Nothing may get longer or slide.
- Walking gives a few degrees, a quick turn or stop about 20, never more than
  29. Standing still they are calm, and lying down the ground holds them.
- After a jump from one place to another nothing swings.
- Take out `Trail` and `Flop`, which this replaces.

## Files

- `SimWembitActor.cpp/.h` and `SimWembitAnim.cpp/.h` in
  `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`

## Done when

- The build and all tests pass.
- Measured in the game with both looks: standing, walking, running, lying.
