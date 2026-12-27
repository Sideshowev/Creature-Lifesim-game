# Report: sim/0014-checks

Built on `sim/0013-notices`. There is no brief for this job. It builds the
scope doc's Step 11 "Running without graphics" and its thirteen "Checks that
creatures live and learn well".

This job changes nothing in the simulation. It adds a tool that measures it.
Three of the thirteen checks fail, and the causes are below. Fixing them is
the next job.

## Done

- `Source/SimCheck/SimCheckMain.cpp` (new): **SimCheck**, a program of its
  own that runs worlds with nothing on screen, about 600 times faster than
  play, and runs the thirteen checks.
  - A **test caretaker** stands in for the hand and follows fixed routines.
    It does only what the hand can do: appear, scratch, slap, carry a loose
    thing, point and speak. Its word lesson is the doc's: get attention, say
    the word, reward.
  - Most checks use **twins**: two worlds from the same seed, one treated
    and one not, so the only difference is the treatment.
  - Every world run writes its **world graphs** and its **event log** as
    CSV files.
  - The same seed gives the same run. Two compilers give the same results,
    line for line.
- `Source/SimCheck/run-checks.ps1` (new): builds and runs it on Windows with
  Visual Studio, like `run-tests.ps1`. **Not run anywhere yet.**
- `Source/SimCheck/run-checks.sh` (new): the same with g++ or clang.

SimCheck is a tuning tool and never part of the game. The player has no way
to speed time up.

## How to run it

    Source\SimCheck\run-checks.ps1            short run, about five minutes
    Source\SimCheck\run-checks.ps1 --full     more seeds and longer runs
    Source\SimCheck\run-checks.ps1 --only word

Output goes to `Intermediate\SimCheck\output`.

## Results of the short run, seed 1

| Check | Result | What was measured |
|---|---|---|
| Alone | pass | Two hatchlings, each alone in the test valley: adult at hour 17 after 452 bites and 6 hours asleep |
| Learning alone | **fail** | See below |
| A lifetime | pass | Both died of old age at 80.0 hours, never out of energy |
| Reward | pass | Six scratches for pulling the toy: it then pulls the toy in 34% to 95% of its decisions, its unrewarded twin in 1% to 2% |
| Punishment | **fail** | The slapped action stops after two or three slaps. Avoiding the hand fails. See below |
| A word | **fail** | See below |
| Forgetting | pass | A lesson never repeated is at 0.63 of its strength after 9 days and 0.53 after 18. Rewarded once a day it grows |
| Sleep | pass | Eight hours on, the twin that slept keeps 0.65 of the lesson, the twin kept awake 0.004 |
| Breeding | pass | The mother had 4 children and died of old age at 80 hours |
| Population | pass | Four founders, 160 hours: 13 living at the end, never more than 15, level over the last 80 hours. 6 died of old age and 13 of hunger |
| Variety | pass | 4.9% of a child's number genes are new, each moved by 2.3% of its range on average. After 20 generations all 8 hatchlings tested fed themselves and stayed healthy |
| Individuals | pass | A twin raised by the caretaker pulls the toy in 65% of its decisions and knows a word. Its twin raised alone does neither |
| Speed | pass | 30 creatures run about 600 times faster than play: 0.08 milliseconds for a step, of which the game takes 20 a second |

A day is an hour of play.

## What the failing checks found

**1. A slapped creature does not come to avoid the hand.** Twelve slaps at
the hand: two of four creatures then stay away, one does not change, and one
spends more time by the hand than its unslapped twin. A slap lowers whatever
the creature was doing at that moment. Nothing ties the hurt to the hand
itself, so once the sting has faded the born pull toward the hand wins again.

**2. Ten lessons spread over two hours do not pin a word down.** The tie
reaches 0.32 to 0.39 and a word is firm at 0.5, so it is never said back.
Ten lessons in a row do reach it (a test covers that), but loose ties fade
by a fifth each hour. The doc's line is about ten clear repeats over two
days of play.

**3. A half-learned word does not visibly turn the eye.** With the word
said, the pupil looked at the bed in 10 of 18 trials. With nothing said, in
9 of 20.

**4. The lesson's scratch teaches a habit by accident.** A scratch rewards
whatever the pupil was doing when it came. If that was running, the next
lesson finds it running again and rewards that too. One pupil was very
hungry for half of its two hours of lessons and ate 5 bites, where a
creature left alone in the same room eats about 60. Seen in a trace: with
fruit in view and hunger at its highest, "run" and "wander" each scored 1.5
and "eat" 0.6.

**5. Learning alone does not show as the doc words it.** A hatchling is
born knowing to eat when hungry, so it does so from the first hour. Its ties
from food to eating do triple by day 12. One of the two then stopped getting
hungry at all, and passes. The other spent its hungry moments pushing the
toy: 60% to 90% of what it decided while hungry.

**6. A toy can take over a creature.** Related to 5: one creature raised
alone pushed the toy in 72% of all its decisions over two hours. Pushing a
toy when it is not bored costs it nothing, so the habit never weakens.

**7. Two or three slaps end a born habit for at least half an hour.** That
passes the check. It may be stronger than wanted.

## Not done

- The Visual Studio build and `run-checks.ps1` were not run.
- A test cannot start from a saved world yet. The doc allows a fresh or a
  saved one.
- The full run (`--full`) was not run for this report.
- The chemistry graph and the decision log are not written out, only the
  world graphs and the event log.
- The "Sleep" check keeps one twin awake by clearing its tiredness once a
  minute. Nothing in the game can do that. A slap would also wake it, but it
  would punish it too.

## Build and tests

SimCheck builds with no warnings with g++ 13 and clang 18 at -O2, with
-Wall -Wextra -Wpedantic -Wshadow -Wconversion as errors, and with
-fno-exceptions -fno-rtti. Five of its checks were run under the address and
undefined-behaviour checkers with no reports.

The 162 tests are untouched and still pass. `run-tests.ps1` does not build
this folder, and neither does Unreal, since it has no module file.

## Questions for the reviewer

1. Should a slapped creature fear the hand itself? The doc says a creature
   slapped heavily comes to avoid the hand. The next job proposes that what
   hurts a creature becomes a little frightening to it, fading over days and
   eased by scratches.
2. Should a lesson's scratch reward what the pupil was doing? It is how all
   other teaching works, and it is what caused finding 4.
3. Learning alone: keep the born instinct to eat and reword the check, or
   weaken the instinct so that there is more left to learn?
