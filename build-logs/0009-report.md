# Report: sim/0009-breeding

Built on `sim/0008-world`. There is no brief for this job. It builds the rest
of the scope doc's Step 8 (Life): mating, carrying an egg, laying, hatching,
and the record of every creature that has lived.

## Done

- `SimCore/Public/SimCreature.h`, `SimCore/Private/SimCreature.cpp`: a creature
  knows whether it is ready to mate (awake, adult and not yet old, healthy,
  well fed, feeling the urge). A mother conceives a child whose genome is
  mixed from hers and the father's with gentle mutation, and whose sex is
  chance. She carries the egg for two hours of play, then has it ready to
  lay. After laying she cannot conceive for ten hours of play.
- `SimCore/Public/SimWorld.h`, `SimCore/Private/SimWorld.cpp`:
  - Mating needs no action of its own. A ready male and a ready female who
    have each chosen to come to the other, and stay within reach for three
    seconds, have mated. The urge falls to nothing in both, and that fall is
    their reward.
  - The mother lays her egg where she stands. An egg is a loose object, so
    anything that can carry can move it. It hatches after an hour of play,
    where it lies or in its carrier's arms.
  - The world can be given a limit on living creatures. Eggs then wait.
    The default is no limit.
  - A record of every life: parents, sex, when it hatched, how many young it
    had, when and how it died (starved, hurt, old age), its age then, and a
    name the game can set. Records stay after the body fades.
  - An egg can be put into the world directly, for a new world's starters.
- `SimCore/Public/SimChemistry.h`, `SimCore/Private/SimChemistry.cpp`: a mother
  carrying an egg uses 30 percent more energy just by living, so she gets
  hungry faster. A mother who carries an egg or rests after laying feels no
  urge to mate.
- `SimCore/Public/SimCreatureGenes.h`, `SimCore/Public/SimNumberGenes.h`: five
  new numbers at the end of the gene list: `MateUrgeNeeded`, `CarryEggSeconds`,
  `RestAfterLayingSeconds`, `EggHatchSeconds`, `CarryingEnergyBoost`.
- `SimCore/Public/SimWorldKit.h`, `SimCore/Private/SimWorldKit.cpp`: an egg
  type among the standard things.
- `SimCoreTests/SimBreedingTests.cpp` (new, 10 tests).

## Not done

- The warning signs before death beyond what the genes already do.
- Parents do not care for their young. That is the design, not a gap.
- If a mother dies while carrying, the egg is lost with her.
- Saving a world, with its eggs and records.
- The Unreal build was not run, and neither was the Visual Studio compiler.
  Run `run-tests.ps1` on Windows before merging.

## Build and tests

Plain C++20, no Unreal. 123 tests, 0 failed, with:

- g++ 13 at -O1 and -O2, clang 18 at -O2, with -Wall -Wextra -Wpedantic
  -Wshadow -Wconversion as errors, and with -fno-exceptions -fno-rtti.
- g++ 13 with the address and undefined-behaviour checkers: no reports.
- All three optimised builds print identical results.

No existing test was changed.

## Measured

Two females and two males, just grown, left alone in the test valley:

- In six valleys, both females had laid and hatched one egg each within
  eight hours.
- A female has a child about every twelve hours at the fastest, so three or
  four in her 45 adult hours.

Four valleys left alone for 160 hours of play (two full lifetimes), starting
from four or six adults:

| | Lowest | Highest |
|---|---|---|
| Lives lived in the valley | 27 | 34 |
| Living at the end | 9 | 15 |
| Died of old age | 7 | 9 |
| Died of hunger | 9 | 12 |

The valley has eight fruit plants and one food machine, which feed about ten
comfortably. Numbers climb past that to twelve or so and stay there, with no
limit set. From then on there is rarely fruit lying about, and creatures are
without energy for 5 to 15 percent of the time. Nearly every death from
hunger was a creature already in old age, a few hours before age would have
taken it: of 77 deaths, two were younger (one at 15 hours, one at 56).

An egg is female half the time: 10,018 of 20,000 in a direct test.

## Questions for the reviewer

1. At its limit the valley is a hungry place. The design says a world should
   run short of food gently, with breeding slowing first. Breeding does slow
   (the urge only rises in a well-fed adult), but not enough to keep everyone
   fed. Two stricter rules were tried: the urge needing a fuller stomach, and
   the urge building over two hours instead of half an hour. Neither made the
   valley less hungry in a way that stood out from chance, and with the slow
   urge two of four valleys died out. Both were taken out again. What should
   happen at the limit is a design choice: leave it to the caretaker, slow
   breeding harder, or let hunger shorten lives as it does now.
2. A small valley can lose one sex by chance. In one trial nine of ten
   hatchlings were male and the valley died out. The coin is fair. Nothing
   guards against it.
3. A male with no ready female feels the urge at full strength all the time.
   He keeps coming to other creatures. If they hit him, he slowly learns not
   to come, and in one trial a few males unlearned the instinct altogether.
4. Sex is chance at conception. It is not in the genome.
5. An egg cannot be harmed. Nothing eats or breaks one.
