# Report: sim/0013-notices

Built on `sim/0012-save`. There is no brief for this job. It builds the
simulation's side of the scope doc's notices (Step 10) and of the views in
Step 11: the event log, the world graphs, the decision log and the readings
behind the caretaker's tools. Drawing them is the game's job.

## Done

- `SimCore/Public/SimWorld.h`, `SimCore/Private/SimWorld.cpp`:
  - An event log. Each event has its time, who it happened to, where, and a
    serial number that only rises, so the game can ask for what is new.
    Logged: a hatching, an egg laid, a mating, a death and its cause, a
    creature in trouble and recovered, each scratch and slap, what the
    caretaker typed, what a creature said, and a word tying firmly.
  - Notices are the events marked for a caretaker who is not watching: an
    egg laid, a hatching, a creature in trouble, a death. Each carries the
    place, so that picking one can jump there.
  - In trouble means five minutes with no energy, or health below half. It
    is told once, and again only after the creature has recovered.
  - The log keeps the newest 2,000 events.
  - World graphs: one sample for each hour of play, with the living by
    stage of life, eggs, food lying about, hatchings, deaths by cause, and
    mean energy and health.
- `SimCore/Public/SimBrain.h`, `SimCore/Private/SimBrain.cpp`: each decision
  now records why it came out as it did: what the links favoured and by how
  much, what came second, the drive felt most, how much a heard word added,
  and whether it was a random try. This changes nothing a creature does.
- `SimCore/Public/SimInspect.h`, `SimCore/Private/SimInspect.cpp` (new): the
  readings. A creature card (name, sex, stage, age, health, the six drives,
  parents and children, words known), the word list (each word, what it is
  tied to and how firmly, the best known first), the decision line, the
  area view (light, warmth, smells, food, eggs, creatures), any chemical.
- `SimCore/Private/SimWorldSave.cpp`: the log and the graphs are saved with
  the world.
- `SimCoreTests/SimNoticeTests.cpp` (new, 8 tests).

## Not done

- The chemistry graph over time. The reading gives a chemical now. Keeping a
  history for every creature is the view's job, or a later one here.
- The brain view as a grid of lit cells, and the genome view beside the
  parents. The data is all reachable. No reading is shaped for them yet.
- The log does not hold every word each creature heard, only what was said
  and by whom. Logging every hearing would be most of the log.
- The Unreal build was not run, and neither was the Visual Studio compiler.
  Run `run-tests.ps1` on Windows before merging.

## Build and tests

Plain C++20, no Unreal. 162 tests, 0 failed, with:

- g++ 13 at -O1 and -O2, clang 18 at -O2, with -Wall -Wextra -Wpedantic
  -Wshadow -Wconversion as errors, and with -fno-exceptions -fno-rtti.
- g++ 13 with the address and undefined-behaviour checkers: no reports.
- All three optimised builds print identical results.

No existing test was changed.

## Questions for the reviewer

1. In trouble is five minutes with no energy, or health below half. In a
   full valley creatures run out of energy often, so there may be many such
   notices there. The numbers are in the world's rules and easy to change.
2. A saved world made before this job no longer loads: creatures and the
   world gained fields. Load reports the wrong build, as designed.
