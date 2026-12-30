# 0183: The Snaggle plays with a ball

Status: ready
Branch: job/0183-snaggle-idle
Depends on: 0182
Unreal version: 5.9

## Goal

Between raids the Snaggle strolls to places at random for a third of its day, and does nothing for fun. It is meant to be
cute as well as dangerous.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `SimWorld.h`, `SimSnaggle.cpp`, `SimSaveFields.h`
- `CreaturesLifeSimGame/Source/SimCoreTests/SimSnaggleTests.cpp`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimSnaggleActor.h/.cpp`, `SimSnaggleAnim.h/.cpp`

## What to build

1. A new state, `Playing`: after a rest, with a ball within 9 m that no waking wembit is within 4 m of, it plays half of
   the time, for 10 to 22 seconds. It crouches, strikes the ball 1.3 m away and runs after it.
2. Chance comes from the Snaggle's own generator. Hunger, tiredness, fear and a warning come first, as before.
3. On screen it crouches with a wiggle, and lunges with a front paw out.

## Done when

- Its day has been measured first.
- Real games have been filmed, and the ball never rolls into it at a wall.
- Warnings, charges, and the births and deaths of wembits stay about the same.
- All tests and the 16 behaviour checks pass and a clean rebuild has no errors.
