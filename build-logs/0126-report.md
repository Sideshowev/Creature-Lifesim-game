# Report 0126: a Snaggle can be dangerous

## Done

- `SimSnaggle.cpp`, `SimWorld.h/.cpp`: temper, charge, injury, and the fright of a
  warning. It never charges the young or the hand.
- `SimSaveFields.h`: the new fields are saved.
- `SimInspect.cpp`, `SimHud.cpp`, `SimDeveloperPages.cpp`: a notice, an event and a
  cause of death of their own.
- `SimSettingsPage.h/.cpp`, `SimPlayerController.cpp`: off, harmless, on.
- `SimValleyActor.cpp`: it lowers its head and bristles while it charges.
- `SimSnaggleTests.cpp`: 4 more tests.

## Not done

- No raids on food, no young Snaggles.
- A wembit that is hit has no animation for it. It is only pushed back.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0126.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 240 run, 0 failed.
- Eight trials of 24 game days, four seeds each. With 6 wembits there were 2 to 5
  charges, with 16 there were 12 to 15. Every charge struck. Lowest health 0.80.
  Nobody died. A test shows that it can kill one whose health is already low.
- Does being hurt teach them? Eight worlds of 12 wembits, 24 game days each. Half
  were made to remember a charge, and the Snaggle was set to harmless. In all eight,
  those that remembered were less often within its reach: 0.29% to 0.38% of their
  waking time, against 0.46% to 0.57%. Close to it they ran 11% to 17% of the time,
  against 1% to 2%.
- The first version failed that check: one charge left too weak a memory to
  frighten, and there was no difference. A charge is now remembered twice as well.
- A world with a Snaggle, saved by the code of job 0125, opened and ran for an hour.
- A test script, not in this commit, played the game: pictures of a charge and of the
  wembit after it, and the setting through all three values. 4.2 ms a frame. After
  that only a size check in `SimSaveFields.h` changed; the game was built and not
  played again.
- Not tested: the charge seen in motion; the new notice on the screen, since the
  camera was beside it and a notice only shows for what is out of view; trials with
  eggs and young.

## Questions

- None. In the trials every charge that began reached its wembit. The time to get
  away is during the warning.
