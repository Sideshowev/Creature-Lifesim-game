# Report: sim/0007-life-stages

Built on `sim/0006-genome`. There is no brief for this job. It builds the
first part of the scope doc's Step 8 (Life): a creature that is born, grows up
and grows old.

## Done

- `SimCore/Public/SimCreature.h`, `SimCore/Private/SimCreature.cpp`: a
  creature can be made from a genome and a sex. It hatches as a baby and grows
  into a child, an adult and an old creature when its age chemical reaches the
  points set in its genome. Growing into a stage switches on that stage's
  genes and wires in that stage's instincts. Nothing it has learned is
  touched. The creature also works out its own maturity (0 at hatching, 1 at
  adulthood) and how far into old age it is.
- `SimCore/Public/SimChemistry.h`, `SimCore/Private/SimChemistry.cpp`:
  - Old age. Healing slows through old age until it stops, and health wears
    away faster and faster. With the default numbers a well-fed creature dies
    at 79.9 hours of play. There is no timer: only health reaching empty kills.
  - The urge to mate now fades in a creature that is not a healthy, well-fed
    adult. Before, it stayed where it was for ever. Fading earns no reward.
- `SimCore/Public/SimBrain.h`, `SimCore/Private/SimBrain.cpp`: the brain can
  take new speeds when the creature grows. Its size is fixed at birth.
- `SimCore/Public/SimNumberGenes.h`: one new number at the end of the list,
  `AgeingHealthPerSecond`. The lifespan range is now 75 to 88 hours.
- `SimCoreTests/TestLife.h`: the test world can hold a creature that grows.
- `SimCoreTests/SimLifeTests.cpp` (new, 9 tests),
  `SimCoreTests/SimChemistryTests.cpp` (3 new tests).

## Not done

- Breeding, carrying an egg and hatching. They need the world, which is the
  next job.
- The warning signs before death (walking slowly, resting often, saying its
  words). An old creature already walks slower and tires sooner through its
  genes; the rest comes with the world and with words.
- Saving a creature.
- The Unreal build was not run, and neither was the Visual Studio compiler.
  Run `run-tests.ps1` on Windows before merging.

## Build and tests

Plain C++20, no Unreal. 90 tests, 0 failed, with:

- g++ 13 at -O0 and -O2, clang 18 at -O2, with -Wall -Wextra -Wpedantic
  -Wshadow -Wconversion as errors, and with -fno-exceptions -fno-rtti.
- g++ 13 with the address and undefined-behaviour checkers: no reports.

The lives in the 0006 tests come out identical to the last digit, so nothing
changed for a creature that is not old.

## Measured

Age at death of a well-fed creature in the test world, in hours of play:

| Genome | Dies at |
|---|---|
| Steady, Curious, Gentle, Lively | 79.9 |
| Hearty | 80.1 |
| Every number at the bottom of its range | 74.6 |
| Every number at the top of its range | 88.6 |
| The shortest life the ranges allow | 72.2 |
| The longest life the ranges allow | 90.7 |

## Questions

- A life ends between about 72 and 91 hours depending on its genes. If that
  spread is too wide or too narrow, the lifespan range is the dial.
- The urge to mate now fades when a creature is hungry or unwell. The scope
  doc says only a well-fed adult feels it, so this follows the doc, but it is
  a change from the earlier branches.
