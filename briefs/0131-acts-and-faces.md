# Brief 0131: what a wembit does can be seen

- **Status:** open
- **Branch:** `job/0131-acts-and-faces`
- **Depends on:** brief 0130
- **Unreal version:** 5.9

## Goal

A wembit that eats, pushes, carries or talks looks like it. Until now it stood still.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`,
  `SimWembitAnim.h/.cpp`, `SimValleyActor.h/.cpp`, and one line of
  `SimGrowthActor.cpp`.
- `build-logs/0131.txt` and `-report.md`.

## What to build

- Eating, pushing, pulling, picking up and hitting, each with its own movement of
  body and arms. Every bite or push shows as one effort.
- A carried thing is held over the head with both arms up. It used to be drawn at
  the feet, inside the wembit.
- Talking and chewing move the mouth. The mouth of the model cannot open, so it goes
  small and wide.
- A wembit that catches its breath leans over and pants.
- A new mood, curious, when it has its mind on a kind of thing it has not met before.
  It wins over boredom, but not over a stronger need.

## Done when

- Pictures show each of these.
