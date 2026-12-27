# Report: sim/0005-overeating

Built on `sim/0004-creature`. There is no brief for this job: it came out of
the review of branches 0001 to 0004.

## Done

- `SimCore/Public/SimChemistry.h`, `SimCore/Private/SimChemistry.cpp`: food
  eaten while the creature is already full is uncomfortable. Punishment added =
  `PunishmentPerFoodWhenFull` (2.0) x the food eaten x how full it is. "How
  full" is 0 at the reserve where hunger is zero and 1 when energy and stored
  food are both at the top. Food that does not fit still counts as eaten. The
  bite waiting to be felt is part of the saved state.
- `SimCoreTests/SimChemistryTests.cpp`: four new tests for the rule.
- `SimCoreTests/SimCreatureTests.cpp`: one new test,
  `Creature_LeavesFoodAloneWhenFull`; a new check in
  `Creature_BlankBrainLearnsToFeedItself` that the link from "hungry while
  looking at fruit" to eating has grown.

## Changed in existing tests

- The bar `Bites > 600` in two creature tests is now `Bites > 500`. A creature
  that eats just what it needs takes 611 to 649 bites in that world over 60
  seeds, which left almost no margin above 600. Chance alone still gives about
  290, so the check still shows learning.

## Not done

- The Unreal build was not run. This job was done on Linux without the engine.
  Unreal does not compile the simulation core yet in any case.
- Not run with the Visual Studio compiler. Run `run-tests.ps1` on Windows
  before merging.

## Build and tests

Plain C++, no Unreal, C++20:

- g++ 13 at -O0 and -O2, clang 18 at -O2, with -Wall -Wextra -Wpedantic
  -Wshadow -Wconversion as errors, and with -fno-exceptions -fno-rtti.
- g++ 13 with the address and undefined-behaviour checkers.
- Every build: `SimCore tests: 61 run, 0 failed`, with identical output.
- The five new tests and the new link check fail on `sim/0004-creature`, so
  they do pin this change.

## Measured (8 hours of play, 60 seeds, the test's fruit world)

| | Before | After |
|---|---|---|
| Bites, blank brain | 756 to 942 | 611 to 648 |
| Share of bites taken while full | about 94% | at most 18% |
| Food eaten with no room for it | about 5 units | none |
| Deaths | none | none |
| Lowest health at the end | 1.00 | 1.00 |

## Questions

- 2.0 is a cautious strength. At 3.0 and above, one blank-brained adult in 40
  ran its energy to zero for a while in a world with fruit every 5 seconds
  before it relearned to eat. Nothing died at any strength tried.
- A lone adult's urge to mate sits at full for its whole life, so its cells
  are lit in every decision and take a share of every lesson. Not changed here.
