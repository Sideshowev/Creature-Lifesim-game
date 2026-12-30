# 0172: Sleepy, hurt and scared show from afar

Status: ready
Branch: job/0172-sleepy-hurt-scared
Depends on: 0171
Unreal version: 5.9

## Goal

From the distance of the follow camera a sleepy, a hurt and a scared wembit can be told apart, and from a calm one.
Until now sleepy and hurt both sat bent over with the face down, and scared stood as still as calm.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitAnim.h` and `.cpp`
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.cpp`

## What to build

1. Sleepy: sits up, its head sinks slowly and jerks up again.
2. Hurt: bends over to its left side, holds it, and keeps still.
3. Scared, while it stands: ducks and trembles, ears flat, and looks one way and then the other.
4. A sleepy or hurt one does not wash, scratch, sniff or stretch to pass the time.
5. No icons and no text. The simulation does not change.

## Done when

- Eight moods have been filmed side by side, from the follow camera's distance and closer.
- Children in the hungry and bored moods, and a hungry wembit that walks off, have been filmed (left over from 0171).
- All tests pass and a clean rebuild has no errors.
