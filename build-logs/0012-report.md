# Report: sim/0012-save

Built on `sim/0011-words`. There is no brief for this job. It lets a whole
world be written to bytes and read back, so that a world can be closed and
picked up again exactly where it was.

## Done

- `SimCore/Public/SimWorld.h`, `SimCore/Private/SimWorldSave.cpp` (new):
  `FWorld::Save` and `FWorld::Load`.
  - A save holds everything: the areas, every thing, every creature with
    its chemistry, its brain, its genome, its words and the egg it carries,
    every egg, the record of every life, the hand and what it holds, the
    time of day, and the state of chance.
  - A loaded world carries on exactly as the saved one would have, step for
    step, to the last digit.
  - Load checks what it is given before it touches the world. It refuses
    bytes that are not a save, a save from another format version, a save
    from a build that lays creatures out differently, and a save that was
    cut short or changed. A refused load leaves the world as it was.
- `SimCoreTests/SimSaveTests.cpp` (new, 4 tests).

## Not done

- Writing the bytes to a file. That is the game's part, and so is the rule
  of one save per world with no going back: the simulation only makes and
  reads the bytes.
- A save belongs to the build that wrote it. When a later build adds a
  number to a creature, old saves stop loading, and Load says so (wrong
  build) instead of guessing. That is fine while the game is being built.
  Before anyone's worlds matter, the save needs a format that survives such
  changes. That is its own job.
- A save from Windows has not been tried on Linux or the other way round.
  Expect it to be refused as the wrong build if the two lay things out
  differently.
- The Unreal build was not run, and neither was the Visual Studio compiler.
  Run `run-tests.ps1` on Windows before merging.

## Build and tests

Plain C++20, no Unreal. 154 tests, 0 failed, with:

- g++ 13 at -O1 and -O2, clang 18 at -O2, with -Wall -Wextra -Wpedantic
  -Wshadow -Wconversion as errors, and with -fno-exceptions -fno-rtti.
- g++ 13 with the address and undefined-behaviour checkers: no reports.
- All three optimised builds print identical results.

No existing test was changed.

## Measured

- A valley with 30 creatures saves to 3.15 MB in about 8 milliseconds and
  loads in about 7.
- A valley of five creatures, an egg and the hand was saved after eleven
  minutes. The saved copy and the original were each run twenty minutes
  more, through a hatching. They matched in every number compared.

## Questions for the reviewer

1. The save is the simulation's own structures written out as they stand.
   It is exact and small to write, and it breaks whenever those structures
   change. Is that acceptable until the design settles?
2. Most of a save is brains: each creature is about 105 KB, and about 80 KB
   of that is its brain's links. A world of 30 is 3 MB. If saves should be
   smaller, the unused part of each brain could be left out.
