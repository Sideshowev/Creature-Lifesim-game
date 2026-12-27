# Report: sim/0011-words

Built on `sim/0010-hand`. There is no brief for this job. It builds the scope
doc's Step 7 (Language): creatures hear words, tie them to what they were
looking at, doing or feeling, answer to words they know, and speak.

## Done

- `SimCore/Public/SimWords.h`, `SimCore/Private/SimWords.cpp` (new): a
  creature's vocabulary, up to 48 words.
  - No word is built in. Each hearing ties the word a little to the kind of
    thing the creature attends to, the action it is doing and its strongest
    drive. The ties that fit the moment grow and the others fade, so
    whichever keeps turning up wins.
  - About ten clear repeats make a word firm. One hearing is never enough.
    A baby, whose every lesson goes in faster, needs about six.
  - A word heard within two seconds of a scratch becomes a word of praise,
    and after a slap a word of scolding. The name the caretaker gave a
    creature becomes its own name.
  - A small typing slip is the same word: one letter wrong, missing or
    extra, or two neighbours swapped, in words of five letters or more.
  - A word that is neither heard nor said fades. One never pinned down is
    gone within a day of play. One that was firm is still understood forty
    hours on. Saying a word keeps it.
- `SimCore/Public/SimCreature.h`, `SimCore/Private/SimCreature.cpp`: a creature
  hears, answers and speaks.
  - The word for a kind of thing pulls its eye to that kind for a few
    seconds, if it can sense one. The word for an action nudges it toward
    that action. Neither forces it.
  - A word of praise it knows is a mild reward, and a word of scolding a
    mild punishment, with no scratch or slap.
  - When it chooses to speak with a strong need, it says its name, if it
    knows it, and its word for the need. With no word for the need it
    babbles. With no need it names what it is looking at, if it has the word.
- `SimCore/Public/SimWorld.h`, `SimCore/Private/SimWorld.cpp`:
  - The caretaker types a word or two. Creatures within eight metres of the
    hand hear. A creature that knows its name and hears it knows where the
    hand is for a moment.
  - The first time a word ties firmly, the creature says it back.
  - Creatures within hearing of a speaker pick up its words, mistakes
    included. A babble teaches nothing.
  - The world keeps what was said for five seconds, for the game to show
    above the speaker.
- `SimCoreTests/SimWordTests.cpp` (new, 17 tests).

## Not done

- A creature does not yet say what it is about to do ("push toy") before it
  does it. It speaks only when it chooses the Speak action.
- Following a request teaches nothing about requests yet. The scope doc
  says rewarding a creature after it follows one should make it follow more
  readily. Today a reward teaches the act, not the listening.
- Starter creatures have no born leaning to speak. A hatchling speaks when
  it tries things at random, and speaks more if that is rewarded.
- Voice. Typed words only.
- Saving a vocabulary. That is the next job.
- The Unreal build was not run, and neither was the Visual Studio compiler.
  Run `run-tests.ps1` on Windows before merging.

## Build and tests

Plain C++20, no Unreal. 150 tests, 0 failed, with:

- g++ 13 at -O1 and -O2, clang 18 at -O2, with -Wall -Wextra -Wpedantic
  -Wshadow -Wconversion as errors, and with -fno-exceptions -fno-rtti.
- g++ 13 with the address and undefined-behaviour checkers: no reports.
- All three optimised builds print identical results.

No existing test was changed. Hatchlings left alone in the test valley do as
well as before: three valleys of four, twelve hours, all living and none out
of energy.

## Measured

- Ten lessons of point-and-say, three seconds apart, teach a standing
  creature the word for a toy. It says the word back on the tenth.
- After that the word alone turns its eye from a nearer bed to the toy for
  a few seconds.
- A creature that knows "push" and is resting beside a toy pushes it when
  asked. One that would much rather rest does not.
- A pupil standing near a creature that keeps saying its word for fruit has
  the word, slip and all, within a minute.

## Questions for the reviewer

1. A word is tied to resting only half as fast as to anything else. A
   creature is usually standing still when it is shown something, and
   without this every word taught that way came out meaning "rest" as much
   as the thing. A word for resting can still be taught. It takes about
   twenty repeats.
2. Slips are forgiven only in words of five letters or more, so "food" and
   "good" stay apart. The cost: two long words one letter apart, such as
   "sleep" and "sheep", cannot both be taught. The second is heard as the
   first.
3. A creature learns its name from hearing the caretaker type it nearby. The
   scope doc says the hand should have the creature's attention. That is
   not checked.
4. Another creature saying a name is just a word to those who hear it.
5. Typed words carry eight metres. Creatures hear each other at their own
   hearing range, 15 metres, and through walls.
6. A vocabulary holds 48 words. When it is full, the least known word makes
   way, unless every word is firm.
