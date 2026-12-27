# Report: sim/0010-hand

Built on `sim/0009-breeding`. There is no brief for this job. It builds the
simulation's side of the scope doc's Step 10: the caretaker's hand. How the
player moves the hand (mouse, camera) is the game's job and is not here.

## Done

- `SimCore/Public/SimWorld.h`, `SimCore/Private/SimWorld.cpp`: the hand.
  - It can be put anywhere in the world, moved, and taken out again.
  - Scratch: reward, and a little less boredom. Slap: punishment and a
    little pain, and fear follows the pain. A slap never lowers health.
  - A second scratch or slap within two seconds adds nothing, so reward and
    punishment cannot be piled on.
  - Carry: it picks up one loose thing (food, fruit, a toy, an egg) and puts
    it down where it is. It cannot pick up a creature, a bed, a plant or a
    machine, or anything a creature is holding.
  - It does one thing at a time: a hand that is carrying cannot scratch,
    slap or point.
  - Point: while the hand stays at a thing, creatures that can see the hand
    are drawn to look at that kind of thing, and that thing is the one they
    look at.
  - Call: a creature near enough to hear knows where the hand is for four
    seconds, in view or not, and is drawn to look at it.
  - It reaches a metre and a half, and not through a wall.
  - A creature knows where the hand is only when it is in view or in reach.
    A sleeping creature does not see it.
  - A creature can come to the hand or run from it. Trying to eat, push,
    pick up or hit the hand does nothing.
- `SimCoreTests/SimHandTests.cpp` (new, 10 tests).

## Not done

- Typed words. That is the next job, with the rest of Step 7.
- Calling is by the creature's number. Matching a typed name to a creature
  comes with words.
- The camera, the screens and the notices are the game's.
- The Unreal build was not run, and neither was the Visual Studio compiler.
  Run `run-tests.ps1` on Windows before merging.

## Build and tests

Plain C++20, no Unreal. 133 tests, 0 failed, with:

- g++ 13 at -O1 and -O2, clang 18 at -O2, with -Wall -Wextra -Wpedantic
  -Wshadow -Wconversion as errors, and with -fno-exceptions -fno-rtti.
- g++ 13 with the address and undefined-behaviour checkers: no reports.
- All three optimised builds print identical results.

No existing test was changed. With no hand in the world nothing behaves
differently from 0009.

## Measured

- A hatchling six metres from the hand, with nothing else about, comes to
  within reach of it inside a minute. That is its born liking for the hand.
- A creature that knows nothing, scratched each time it speaks to the hand,
  speaks at every one of its 240 decisions in the fifth minute. By chance it
  would be about 20.
- A creature born believing that hitting toys is good, slapped each time it
  hits one, stops after six slaps.

## Questions for the reviewer

1. A creature can eat food out of the hand, but cannot take it from the
   hand. Feeding by hand seemed worth having. Taking would let a creature
   pull things away from the caretaker.
2. Pointing does two things: it draws the eye to that kind of thing, and it
   makes the thing pointed at the one the creature looks at, even when
   another of the same kind is nearer. Without the second part pointing at
   one toy among several would be useless.
3. A call is heard through walls, up to the creature's hearing range (15
   metres). A called creature knows where the hand is even behind it.
4. Six slaps to overturn a born lesson may be too few or too many. The
   scope doc says heavy slapping can undo a hatchling's liking for the hand.
5. Trying to eat or push the hand is a small disappointment, like any act
   that does nothing. So a hatchling that pesters the hand slowly learns
   not to. Is that wanted?
