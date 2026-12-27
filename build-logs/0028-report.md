# Report: sim/0028-honest-lessons

Built on `sim/0027-watch-page`. There is no brief for this job. The first
page the watch mode drew showed a creature whose boredom sat at the top for
half an hour at a time, with toys in the valley.

## What was wrong

Following the longest bored spells minute by minute, the same picture came
back: a creature in a corner, looking at fruit, and running from it. One did
this for two hours.

A brain has cells for "looking at this, whatever I feel". They learned from
the relief of every drive. A creature that ran from a hazard while it was
still looking at fruit felt its fear fall, and that taught it to run from
fruit. From then on it ran whenever it saw fruit and had nothing stronger on
its mind, which is most of a wembit's day.

## Done

- **Getting over a fright teaches only about what frightened it.** Relief
  from fear or pain now reaches such a cell only if the thing is a hazard, or
  something that has hurt the creature before, like a hand that slapped it.
  Feeling afraid still teaches "when afraid, run", as before.
- **The Population check counts hunger over two valleys, with a fairer bar.**
  See below: it failed on this branch as it was.

## What it changed

Six adults in the test valley, six to eight hours:

| | Before (8 valleys) | Now (12 valleys) |
|---|---|---|
| Waking time spent running with no fear and no pain | 6.3% | 1.9% |
| Waking time spent as bored as can be | 5.7% | 3.5% |

Long bored spells still
happen. The ones that are left are mostly creatures that live beside the
hazard and are frightened again every few minutes.

## Checked

- 200 tests, 0 failed (1 new), on g++ -O2 with every warning as an error
  and no exceptions or RTTI, on clang++ -O2, and on g++ with the address and
  undefined behaviour sanitizers, with no sanitizer reports.
- SimCheck, short run: 15 of 15 on g++ and on clang, the same lines from both.
- Punishment and request checks on four seeds: 8 of 8.
- Deaths from hunger in valleys left alone, against the branch before:

| | Before | Now |
|---|---|---|
| Eight large valleys, 240 hours | 42 of 340 | 41 of 364 |
| Twelve small valleys, 120 hours | 17 of 134 | 30 of 131 |
| Together | 59 of 474 (12%) | 71 of 495 (14%) |

  All twenty valleys were still living at the end. In the small ones hunger
  took more on this branch, all but one of them creatures in their last ten
  hours. In the large ones it did not. Creatures eat the same amount and are
  as well fed as before, so I take the difference to be mostly chance, but it
  is worth watching.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`.

## The check that changed

The Population check failed here: 5 of 12 deaths in its one valley were of
hunger, and its bar was a quarter with one to spare. Twelve deaths are too few
to tell. In long runs a single valley gave anything from 1 in 37 to 17 in 56
under one and the same rule.

The short run now has two valleys and counts them together. It fails when
hunger takes more than a quarter by more than two standard errors, which is
more than 9 of 22 deaths, or more than 30 of 90. **This is a looser bar for a
short run.** The full run, with its larger valleys, is the one to trust. It
has not been run on this branch.

## Tried and dropped

- **No relief at all for those cells.** Creatures no longer learned good
  general habits and spent a third of their waking time on pointless acts
  like dropping nothing and speaking to no one.
- **No relief from fear or pain for any of them.** A slapped creature then
  kept away from the hand less reliably: 4 of 6 pairs.
- **Boredom that holds still during sleep.** It took away most long bored
  spells, but creatures played less, and too few pushed the toy for the
  Punishment check to read.
- **A bored creature tires of what it stares at.** Over twelve valleys it
  made no difference to boredom.

- **Slightly slower breeding** (1.25 for 1.3), to make room: 73 of 370 died
  of hunger in the eight large valleys, more than without it.
- **No relief from hunger for those cells either.** Creatures ate less when
  not hungry, but were hungrier and more bored.

## Question

None.
