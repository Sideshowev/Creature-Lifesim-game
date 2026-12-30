# Brief 0125: the first Snaggle

- **Status:** open
- **Branch:** `job/0125-first-snaggle`
- **Depends on:** brief 0124
- **Unreal version:** 5.9

## Goal

One Snaggle lives in the valley, with needs and a memory of its own. It is grumpy
and worth watching, and it cannot hurt anybody yet. The developer chose a rival that
is cute and can be dangerous. The danger comes in a later job.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: new `Private/SimSnaggle.cpp`;
  `Public/SimWorld.h`, `Public/SimPlay.h`, `Public/SimOpenValley.h`,
  `Private/SimWorld.cpp`, `Private/SimPlay.cpp`, `Private/SimOpenValley.cpp`,
  `Private/SimSaveFields.h`.
- `CreaturesLifeSimGame/Source/SimCoreTests/`: new `SimSnaggleTests.cpp`.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimValleyActor.h/.cpp`,
  `SimSettingsPage.h/.cpp`, `SimPlayerController.cpp`.
- `build-logs/0125.txt` and `-report.md`. The pictures show the wembit model, so they
  stay out of the repository.

## What to build

- Its own hunger, tiredness and fear; a memory of how much food it saw in each area;
  its own random numbers, so that the wembits' luck does not change.
- It eats fruit, sleeps in a den at the far corner of the Tangle, and roams. It is
  awake more by night. It never enters an area with a lamp, nor the ramp.
- It turns, bristles and stamps at a wembit, or at a hand it does not trust, that
  comes too close. If that does not help, it walks off. Nobody is hurt.
- Trust in the caretaker grows slowly from food the hand lays down near it and from
  scratches. A slap undoes a good part of it. A friend comes to the hand.
- Wembits sense it as a Critter, a kind that nothing used. The brain's lists do not
  grow, so older worlds still open.
- New worlds have one. The World settings page switches it off and on.
- Plain shapes, until its model can walk.

## Done when

- Tests cover all of the above, and long trials show that a family lives as well
  with it as without it.
- Pictures show it roaming, warning, eating and asleep.
