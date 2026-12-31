# 0338: Weight in the body

Two more things make the bodies look rigid. A wembit that looks to the side
turns only its head and neck. And when it starts or stops walking, its upper
body goes along as one piece with the hips.

## Do

- Use the springs of job 0337 for the upper body too: it comes after the hips
  when they start, stop or turn. A few degrees while walking, at most 12.6.
- Let the shoulders take a third of a look to the side.
- Neither may move hands that hold something, carry, hug, or are on its own
  head. Lying down, neither happens.

## Files

- `SimWembitActor.cpp/.h` and `SimWembitAnim.cpp/.h` in
  `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`

## Done when

- The build and all tests pass.
- Measured in the game, and looked at in ordinary moments at 4K.
