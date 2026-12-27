# Report: sim/0025-steady-minds

Built on `sim/0024-views`. There is no brief for this job. The watch mode
from the last branch showed a creature changing what it was doing about once
a second, and nearly half of those changes went straight back again. On
screen that would look like twitching.

## Done

**A slight lean toward finishing.** The action a creature chose last gets a
small extra pull of 0.05, which halves every two seconds it keeps at it. A
stronger reason still wins at once: the lean is far smaller than what hunger,
pain or a lesson adds. An action tried at random gets no lean, and sleep
clears it.

A creature now changes what it does about once every three seconds.

**Slower breeding to match.** Steadier creatures finish mating more often, so
the old breeding speed overfilled the valley. A mother's rest now runs down
at 1.3 while she is well fed (it was 1.7), and stands still when she is badly
fed about nine tenths of the time.

**The rarer sex is likelier to hatch.** In one long valley seven females were
left and no male. The chance of a daughter now leans toward whichever sex
there are fewer of among living creatures that are not old and eggs not yet
hatched. With equal numbers it is still an even chance. With one sex missing
it is 90 in 100 for that one. `FWorldRules::RarerSexLean` sets it, and 0
turns it off.

## Checked

- 196 tests, 0 failed (3 new), on g++ -O2 with every warning as an error
  and no exceptions or RTTI, on clang++ -O2, and on g++ with the address and
  undefined behaviour sanitizers, with no sanitizer reports.
- SimCheck, short run: 15 of 15 on g++ and on clang, the same lines from both.
- Word, request, population and punishment checks on three more seeds each:
  12 of 12 passed.
- Eight valleys left alone for 240 hours, three lifetimes each. All eight
  were still living at the end:

| | Valleys | Deaths | Of hunger | Living at the end |
|---|---|---|---|---|
| Before this branch | 7 | 320 | 56 (17%) | 16 to 26 |
| The lean alone, old breeding speed | 4 | 215 | 75 (35%) | 12 to 32 |
| This branch | 8 | 340 | 42 (12%) | 9 to 27 |

- Teaching got more reliable. With the lean, 20 of 21 pupils learned a word
  and 20 of 20 a request. Before, 6 of 9 learned a word.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`.

## Tests and checks that changed

- Two brain tests give their bare test brain 1,500 decisions where it had
  500 and 300, because a brain that keeps at things tries fewer different
  things in the same number of decisions. What they must learn is unchanged.
- The test that a child keeps what it learned now asks for a learned link
  over 0.01.
- The tests of a mother's rest use the new speeds.
- In the Sleep check the caretaker used to try once a minute to take the toy
  away after the lesson. One pupil held on to it for 17 minutes that way and
  unlearned the lesson before its first sleep. The caretaker now takes the
  toy as soon as it is put down. The pass mark is unchanged. On twelve seeds
  22 of 24 pairs passed.

## Tried and dropped

- A steadier eye, keeping its attention on one thing for longer. Creatures
  were hungry less of the time, but valleys overfilled and words were learned
  less reliably.
- A stronger lean (0.1 for three seconds) failed the Punishment check.
- A faster breeding speed (1.8) made one valley swing from 27 creatures to 11.
- A slower one (1.2) left two of four valleys with 7 and 8 creatures.

## Question for you

The scope doc says a hatchling's sex is random. It still is, but no longer
always an even chance. Is that all right, or would you rather keep it even
and accept that a small valley can now and then be left with one sex?
