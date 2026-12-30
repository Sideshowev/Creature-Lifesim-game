# Brief 0126: a Snaggle can be dangerous

- **Status:** open
- **Branch:** `job/0126-snaggle-danger`
- **Depends on:** brief 0125
- **Unreal version:** 5.9

## Goal

The Snaggle can hurt a wembit, and rarely kill one, but never without a warning
first. Wembits learn to keep away from it.

## Files

- `CreaturesLifeSimGame/Source/SimCore/`: `Public/SimWorld.h`,
  `Private/SimSnaggle.cpp`, `Private/SimWorld.cpp`, `Private/SimInspect.cpp`,
  `Private/SimSaveFields.h`.
- `CreaturesLifeSimGame/Source/SimCoreTests/SimSnaggleTests.cpp`.
- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimSettingsPage.h/.cpp`,
  `SimPlayerController.cpp`, `SimHud.cpp`, `SimDeveloperPages.cpp`,
  `SimValleyActor.cpp`.
- `build-logs/0126.txt` and `-report.md`.

## What to build

- A temper. Each warning that nobody takes raises it, less so in a Snaggle that
  trusts the caretaker. It falls again with time.
- Once it has had enough, it charges the grown wembit that stayed. Reaching it costs
  that wembit health and causes pain, and pushes it back. Then the Snaggle leaves and
  has patience again.
- It never charges the young, or the hand.
- A warning frightens a little. One charge is enough for a wembit to dread it.
- A notice when a wembit is hurt, and a cause of death of its own in the records.
- The settings line has three values: off, harmless (warns, never charges) and on.

## Done when

- Tests cover this. Long trials show that a family lives on beside it, and that
  wembits that were hurt keep further away than those that never were.
