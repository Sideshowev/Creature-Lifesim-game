# Report: sim/0016-requests

Built on `sim/0015-tuning`. There is no brief for this job. It builds three
lines of the scope doc's language step that were not built yet:

- "When it is about to act, it says its words for the action and the thing.
  That tells the player what to reward or punish."
- "Both together make a request. The creature follows it when the nudge and
  its own wants outweigh everything else it could do."
- "Rewarding a creature after it follows a request makes it follow requests
  more readily."

## Done

**1. It says what it is about to do.** When a creature chooses to speak and
has no need to speak of, it says its word for the act it would otherwise be
doing and its word for the thing: "push toy". It says the thing only with an
act that is done to a thing. Knowing only one of the two words, it says that
one. With a need as well, it takes turns: "pip hungry", then "push toy".

**2. Readiness to follow requests.** Each creature has a readiness from 0 to
1, shown on its card. A reward that comes while it does what a word asked, or
just after, raises it by a twelfth of what is left. About ten rewarded
requests bring it halfway. A punishment in the same moment lowers it by a
quarter. It makes every word the creature knows nudge harder: up to three
times as hard for an act, and half as hard again for a thing.

**3. Only a real request counts.** A word asks something only if the
creature was not already doing the act, or looking at the thing, when it
heard it. A word said over what it is doing anyway is naming, as in a
lesson, and a scratch then does not make it readier.

**4. What already has a name takes a new word slowly.** A thing, an act or
a feeling that the creature has a firm word for takes a new word at half
speed. Before this, "pull" said each time a creature pulled a toy came to
mean the toy or the pulling by a coin toss, since both were there every
time. Now a creature that knows "toy" takes "pull" to mean pulling. A second
word for one thing can still be learned. It takes 14 to 20 lessons, not 9.
This is not in the scope doc. Young children do the same.

**5. SimCheck: a fourteenth check, "A request".** It is not one of the
design's thirteen. The caretaker teaches "toy" by pointing and "pull" by
saying it each time the pupil pulls the toy. Then it asks, in paired trials
from one saved moment, with and without the words. One copy of the pupil is
then asked twenty times and scratched each time it does as asked. Its twin
is scratched as often for pulling the toy with nothing asked.

## What the request check found, short run, seed 1

| | pupil 1 | pupil 2 | pupil 3 |
|---|---|---|---|
| Lessons for "toy" and for "pull" | 8 and 8 | 9 and 9 | 9 and 9 |
| Asked "toy", it pulled the toy | 0 of 27 | 0 of 28 | 0 of 30 |
| Asked "pull" | 24 of 27 | 25 of 28 | 23 of 30 |
| Asked "pull toy" | 24 of 27 | 25 of 28 | 23 of 30 |
| Readiness after twenty requests, rewarded when followed | 0.66 | 0.60 | 0.71 |
| Readiness of its twin, rewarded as often unasked | 0.00 | 0.00 | 0.00 |
| Asked "pull toy" while busy, before | 29 of 34 | 7 of 37 | 25 of 32 |
| The same, the one rewarded for doing as asked | 27 of 28 | 36 of 38 | 25 of 25 |
| The same, its twin | 25 of 30 | 21 of 35 | 25 of 29 |

Each count is of the moments in which it would not have pulled the toy
anyway. In no trial did it pull the toy unasked and not when asked. "Busy"
means that what it favoured scored 0.3 or more, which is fifteen times what
a creature with nothing on its mind scores.

## Findings

**1. To a creature with nothing on its mind, a word it knows is close to a
command.** Asked "pull", pupils pulled the toy in 77% to 98% of the moments
they would not have. A probe gave six creatures the two words with no habit
of pulling at all, and they did as asked in 90% to 98%. The reason is plain
in the numbers: an idle creature's favourite act scores about 0.02, and a
known word nudges by about 0.2. The doc says a word nudges and never forces,
and that a creature follows a request when the nudge and its own wants
outweigh everything else. An idle creature has no wants to outweigh. Whether
that is wanted is question 1 below.

**2. Readiness shows where a creature has something else it wants.** For
pupil 2, asked while busy: 19% before, 95% once rewarded for doing as asked,
60% for its twin. The other two were near the top already.

**3. The word for the thing does nothing by itself here.** "toy" turns the
eye to the toy, as the word check shows. Looking at the toy did not make
these pupils pull it within five seconds.

**4. A creature that never tries a thing cannot be taught the word for
it.** In the full run with six pupils, two or three never pulled the toy of
their own accord in three hours, so the caretaker had nothing to name and
nothing to reward. They are marked `--`. The hand has no way to show a
creature what to do. That is question 2 below.

**5. Rewarding a followed request also teaches the act itself.** The scratch
that raises readiness also strengthens "when the toy is here, pull". Both
are by the design. The twin that is scratched as often unasked is there to
tell the two apart.

## Not done

- The Visual Studio build, `run-tests.ps1` and `run-checks.ps1` were not
  run. Nothing here has been built on Windows.
- The full run of all fourteen checks was not run on this branch. The
  request check alone was run in full on seeds 1 and 3.
- A creature does not yet have a born leaning to speak to the hand. Left
  alone, a creature chooses to speak in about 3% of its waking moments.
- A creature's own speech is not marked as a plan or a need for the screen.
  The words alone say which.

## Build and tests

174 tests, 0 failed, with g++ 13 and clang 18 at -O2, with -Wall -Wextra
-Wpedantic -Wshadow -Wconversion as errors, with -fno-exceptions -fno-rtti,
and under the address and undefined-behaviour checkers with no reports. All
builds print the same lines. Three tests are new.

SimCheck's short run passes all fourteen checks and prints the same lines
with g++ and clang. The request and word checks were run under the address
and undefined-behaviour checkers with no reports.

The save format gained fields, so a world saved by an earlier build does not
load. That was already so for every build: the format is tied to the build.

## Questions for the reviewer

1. **Should an idle creature do as it is asked nine times in ten?** If not,
   the base nudge can be made small, so that a creature never rewarded for
   following does as asked now and then, and one that has been rewarded
   does so mostly.
2. **How should a caretaker get a creature to try something new?** Today
   only chance does it. The hand could show the act: push the toy itself
   while the creature watches, and a watching creature leans toward doing
   the same.
3. **Is "what has a name takes a new word slowly" wanted?** It is what lets
   "pull" and "toy" be told apart.
4. **Should readiness be one number for a creature, or one for each word?**
   It is one for the creature: being rewarded for "pull" also makes it
   readier to "come".
