# Report: sim/0008-world

Built on `sim/0007-life-stages`. There is no brief for this job. It builds the
scope doc's Step 9 (World and ecology) and the world's half of Step 4 (Senses
and attention): a place with areas, light, smell, plants and things, where
creatures see, smell, walk and act. Until now a creature lived in a test
harness that put fruit beside it. Now it has to find its food.

## Done

- `SimCore/Public/SimWorld.h`, `SimCore/Private/SimWorld.cpp` (new): the world.
  - Areas: rectangles joined by open sides or doorways. Each has its own
    light and its own smells.
  - Day and night: one hour of play from dawn to dawn. Daylight reaches an
    area by how open it is. A lamp shines day and night.
  - Smell: food, fruit, creatures and hazards each give off a smell that
    builds up in their area and seeps to the areas joined on.
  - Things: fruit that rots, plants that bear fruit by light and warmth,
    food, a machine that gives food when pushed and then needs time, toys,
    beds, hazards.
  - Senses: touch, sight (a cone, blocked by walls, passing through
    doorways), and smell for what cannot be seen. A thing pulls attention
    harder when it moves, is new, or has just hurt.
  - Acting: a creature walks, wanders, follows a smell, eats, pushes, pulls,
    picks up, drops, hits, runs, rests and sleeps. Bodies stay five minutes
    after death and then fade.
- `SimCore/Public/SimWorldKit.h`, `SimCore/Private/SimWorldKit.cpp` (new): the
  standard things and a small test valley with the four named places (the
  Cradle, the Terraces, the Works behind a doorway, the Tangle with a hazard).
  The valley is a test bed, not the game's map.
- `SimCoreTests/SimWorldTests.cpp` (new, 18 tests), 3 new brain tests, 2 new
  chemistry tests.

## Changes to the brain and the chemistry

Living in a world showed up faults that the old test harness could not. Each
of these was found by watching creatures go wrong, and each has a test.

- Relief teaches only its own drive. Before, any reward taught every link
  just used, so a bored, hungry creature that pushed a toy learned to push
  things when hungry. Now relief from boredom teaches what to do when bored.
  Reward from outside (a scratch, praise) and punishment still teach
  everything just used.
- Punishment never teaches a creature to look away. Before, a hungry creature
  that was hurt or disappointed near fruit learned not to look at fruit when
  hungry, and the hungrier it got the less it looked. One stood beside fruit
  for two hours with no energy. Now attention learns from good outcomes only.
- Being hurt is its own punishment. Pain or fear arriving now punishes what
  the creature was doing. Before, stepping into danger cost nothing and
  stepping out earned a reward, so creatures learned to hover at the edge.
- Pain wearing off by itself earns no reward. Only something the creature did
  can earn one.
- An act that does nothing is a small punishment (pushing a plant, eating a
  bed). Before, it cost nothing, so useless habits never faded.
- A random try is kept up for a second and a half. Before, a try lasted one
  decision, a quarter of a second, too short to reach a bite or a push. The
  share of time spent on random tries is about the same.
- Wandering lowers boredom when the creature arrives somewhere, not for every
  second of walking.
- Darkness makes a creature sleepier, so they mostly sleep at night.
- Bug fixed: a creature that died while carrying something kept hold of it.

Four new numbers were added at the end of the gene list: `TirednessInDarkBoost`,
`ExploreHoldSeconds`, `FutileActPunishment` and `PunishmentPerHurtRise`.
`WanderBoredomRelief` took the place of the per-second number it replaces.

## Not done

- The hand. Nothing can scratch, slap, carry or speak yet.
- Breeding, eggs and hatching: the next job.
- Words. A creature can choose Speak and nothing comes of it.
- Finding a path through more than one doorway is done by a table of which
  neighbour is nearer. There are no obstacles inside an area.
- Saving a world.
- The Unreal build was not run, and neither was the Visual Studio compiler.
  Run `run-tests.ps1` on Windows before merging.

## Build and tests

Plain C++20, no Unreal. 113 tests, 0 failed, with:

- g++ 13 at -O1 and -O2, clang 18 at -O2, with -Wall -Wextra -Wpedantic
  -Wshadow -Wconversion as errors, and with -fno-exceptions -fno-rtti.
- g++ 13 with the address and undefined-behaviour checkers: no reports.
- All three optimised builds print identical results.

Lives in the 0006 and 0007 tests are no longer identical to before, because
the brain learns differently now. No existing test's bar was lowered.

## Measured

Hatchlings left alone in the test valley for 12 hours of play, nobody feeding
or teaching them. 14 valleys in all:

| Hatchlings | Valleys | Died | Lowest health | Ran out of energy |
|---|---|---|---|---|
| 1 | 4 | 0 | 0.99 | one, for under two minutes |
| 4 | 6 | 0 | 0.98 | none |
| 8 | 4 | 0 | 0.98 | none |

They eat 27 to 32 bites an hour each, sleep 37 to 39 percent of the time and
walk about a kilometre an hour. Before the fixes above, in the same valleys,
creatures went without energy for up to two hours and health fell as low as
0.10.

Speed: about 610,000 creature-steps a second on one core, so 30 creatures run
about a thousand times faster than play.

## Questions for the reviewer

1. An action aimed at a thing out of reach walks the creature to it first.
   So "eat" on fruit six metres away means "go and eat it". The other way is
   for creatures to learn to come first and then act. This way is much easier
   on a hatchling. Is it too easy?
2. Run flees a hazard the creature can feel close by, whatever it is looking
   at. Otherwise a frightened creature looking at fruit ran from the fruit,
   sometimes toward the hazard.
3. Attention now learns from good outcomes only (see above). A caretaker's
   slap still teaches a creature not to do a thing, but can no longer teach
   it not to look at a thing.
4. The hazard in the Tangle hurts and frightens and wears health down slowly.
   It cannot kill at a touch.
5. A creature smells other creatures only where the smell is stronger next
   door, since its own area always smells of itself.
