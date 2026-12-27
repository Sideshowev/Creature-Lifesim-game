# Report: sim/0006-genome

Built on `sim/0005-overeating`. There is no brief for this job. It builds the
scope doc's Step 6 (Genome and instincts).

## Done

- `SimCore/Public/SimCreatureGenes.h` (new), `SimCore/Private/SimCreatureGenes.cpp`
  (new): everything a genome sets for one creature. `FCreatureGenes` moved here
  from `SimCreature.h` and grew five groups: reactions (what a scratch, a slap
  or a word does), senses, body, life stages and looks. It also carries the
  lessons the creature is born knowing.
- `SimCore/Public/SimNumberGenes.h` (new): the list of the 85 numbers a gene can
  set, each with the range it must stay inside.
- `SimCore/Public/SimGenome.h`, `SimCore/Private/SimGenome.cpp` (new):
  - A genome is a list of up to 256 genes. A gene sets one number, or wires in
    one instinct, or one pull of attention. A gene can be for one sex only and
    can switch on at a later stage of life. A later gene for the same number
    overrides an earlier one.
  - `Express` builds a creature's numbers for its sex and stage. Every value is
    brought inside its range first, so a damaged genome still builds a healthy
    creature.
  - `MakeChild` mixes two parents in runs of genes, then gives each gene a
    small chance (1 in 20) of a small nudge (at most 5% of its range).
    A mutation never changes what a gene is, only its value.
  - Five starter genomes: Steady, Curious, Hearty, Gentle and Lively. All have
    the same 107 genes in the same order, so any two can breed. Steady, grown
    up, is exactly the default creature the other tests use.
- `SimCore/Public/SimBrain.h`, `SimCore/Private/SimBrain.cpp`: an instinct can
  carry its own strength. The brain also does less work per step (it keeps a
  note of which cells are in use and which links are marked). Results are
  identical to before, to the last digit, over 36 two-hour lives.
- `SimCore/Private/SimCreature.cpp`: a creature wires the instincts in its
  genes into its brain when it is made.
- `SimCoreTests/TestLife.h` (new): the small test world, moved out of
  `SimCreatureTests.cpp` so the genome tests can use it too.
- `SimCoreTests/SimGenomeTests.cpp` (new): 17 tests.

## Changed in existing tests

- `SimCreatureTests.cpp` now takes its test world from `TestLife.h`. No check
  changed.

## Not done

- A creature does not grow through its stages yet. The genome can say what a
  baby, child, adult and old creature are; the creature living through them
  is the next job.
- Nothing uses the reactions, senses, body and looks numbers yet. They are in
  the genome so that breeding can already change them.
- Saving a genome to a file.
- The Unreal build was not run, and neither was the Visual Studio compiler.
  Run `run-tests.ps1` on Windows before merging.

## Build and tests

Plain C++20, no Unreal. 78 tests, 0 failed, with:

- g++ 13 at -O0 and -O2, clang 18 at -O2, with -Wall -Wextra -Wpedantic
  -Wshadow -Wconversion as errors, and with -fno-exceptions -fno-rtti.
- g++ 13 with the address and undefined-behaviour checkers: no reports.

The whole suite takes about 25 seconds unoptimised on Linux (it was 10 before
this job; the new life tests are most of it).

## Measured

"No mix of genes is born unable to live" is tested by letting creatures live
in the test world:

- Every starter, at every stage of life, for 4 hours: none dips below 0.3
  energy, all end at full health.
- All numbers at the bottom of their ranges, all at the top, and the hardest
  body the ranges allow (burns the most, digests and learns the slowest,
  sleeps the most): the same.
- Outside the tests: 120 genomes drawn at random across the full ranges, for
  8 hours each, in three worlds (fruit every 20, 10 and 5 seconds): none in
  trouble, lowest energy never below its starting 0.7.

That test caught one problem while the ranges were being set: a baby with the
highest energy use and the most sleep the first ranges allowed could not eat
enough in the test world while awake. Three ranges were narrowed (energy use,
how fast it tires, how fast sleep rests it) until it could.

## Questions

- The five starters and their names are a first proposal. So are the looks
  numbers (coat, dapples, eyes, ears, tail, fur, antennae, build): they are
  dials for the art to read later.
- The stage numbers (a baby is 0.45 of adult size and walks at half speed, an
  old creature walks at 0.7 speed and heals at half speed) are first guesses
  for tuning.
