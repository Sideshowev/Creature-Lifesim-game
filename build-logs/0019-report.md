# Report: sim/0019-pangs

Built on `sim/0018-warning-signs`. There is no brief for this job. It takes
up the first question of that branch's report: hunger pangs seemed to do
harm in a famine.

## What was wrong

Since `sim/0015-tuning` a very hungry creature (hunger above 0.8) feels a
pang every five seconds, a small punishment for whatever it is doing. The
point was that a habit picked up by accident should not outrank eating for
hours.

In a valley short of food there is often nothing to eat, so the pangs fell
on everything, looking for food included. A starving creature learned that
nothing was worth doing. Measured on the branch before this one, in valleys
of fourteen where the valley feeds ten: when a weak creature's favourite
act was anything but eating, it scored about -2.

## Done

**The pang's clock runs only while the creature is doing something other
than getting food.** Two things count as getting food:

- going to eat food it can see or smell, and eating it;
- wandering in search, when there is no food to see or smell.

Wandering off with food in view still brings pangs. So does trying to eat
what is not food, and every other act. Asleep there are none, as before.

`FBodyState::bAfterFood`, which the creature sets each step from what it is
doing and what it senses.

## What it does

Eighteen valleys each way: fourteen adults that cannot breed in the plain
test valley, which feeds ten, for thirty hours.

| | Pangs as before | Pangs off | The new rule |
|---|---|---|---|
| Times a creature fell under half health | 63 | 68 | 59 |
| Recovered by itself | 30 | 48 | 47 |
| Died | 32 | 16 | 9 |
| Alive at the end, of 252 | 219 | 236 | 243 |
| While weak: bites an hour | 10.8 | 14.9 | 21.8 |

The new rule does better than no pangs at all: the pangs that are left push
a starving creature toward looking for food and away from everything else.

Pupils kept busy with lessons still eat. In the word check they were very
hungry 6% to 12% of the time, against 8% to 20% on the branch before.

## Checked

- 180 tests, 0 failed, on g++ -O2 with every warning as an error and no
  exceptions or RTTI, on clang -O2 the same, and on g++ with the address
  and undefined-behaviour sanitizers: identical results, no sanitizer
  reports.
- SimCheck, short run: 14 of 14 on g++ and on clang, the same lines from
  both.
- SimCheck, the population check in full, on seeds 1 to 4: passes, all
  four valleys.

  | Valley | Living at the end | Most at once | Deaths of old age | Deaths of hunger | Low on energy |
  |---|---|---|---|---|---|
  | seed 1, first | 24 | 27 | 40 | 8 | 3.5% of the time |
  | seed 1, second | 19 | 26 | 36 | 4 | 2.8% |
  | seed 3, first | 16 | 31 | 39 | 14, two of them young | 4.9% |
  | seed 3, second | 20 | 25 | 40 | 9 | 3.6% |

  The first valley of seed 3 is the one that died out on the two branches
  before this one. Here it lasts. It also only just passes on hunger: 14
  deaths in 53, where the check allows 14.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`. A full run of all 14 checks was not
repeated on this branch.

## Why a valley died out on the branches before

Watched ten hours at a time on `sim/0017-crowding`, the valley that died
out went like this:

- The eight founders, all the same age, had 13 young in their first thirty
  hours as adults, while food was plentiful.
- Those 13 grew up together. With about 20 creatures in the valley, adult
  females were well fed (energy of 0.9 or more) only 17% to 49% of the
  time.
- The crowding rule from that branch lets a mother's rest run down only
  while she is well fed. Under about 39% of the time, it does not run down
  at all, and she waits the longest the rule allows: 35 hours. Her adult
  life is about 48 hours. So each could have one egg at most. Together
  they had 3.
- When that generation grew old there were no adult males left, and the
  last creature died at 188 hours.

So the rule falls off a cliff: a little too crowded, and a generation has
almost no young. This branch does not change the rule. The valley lasts
here because starving creatures now find food and stay fed. The cliff is
still there. See the third question.

## Questions

1. **Is wandering the right thing to spare?** A starving creature that
   wanders with no food about is spared its pangs whether or not it is
   getting anywhere. Nothing measured here shows that going wrong.
2. **Hunger still punishes.** Question 2 of the `sim/0015-tuning` report
   stands: the doc has drives reward a creature when they fall, and says
   nothing of a drive that punishes by being high.
3. **The crowding rule still has its cliff.** A longest rest of 20 hours
   in place of 35 kept two trial valleys at 18 to 29 creatures from hour
   60 to hour 240, but 21 of 58 deaths in one and 18 of 52 in the other were of
   hunger, which is too many. So a shorter rest trades dying out for
   starving, and
   the right fix is something gentler than either: a rest that lengthens
   smoothly as food gets short, with no point where it stops running down.
   That is a job of its own.
