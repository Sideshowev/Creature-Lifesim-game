# Report: sim/0017-crowding

Built on `sim/0016-requests`. There is no brief for this job. It takes up a
line the scope doc marks as decided, in Step 9:

> Running short of food. A world can run short, gently. A modest population
> is always fed, and a crowded world breeds more slowly long before anyone
> starves.

Before this job that was not so. Breeding did not slow until creatures were
already going hungry, and in a full valley more creatures died of hunger
than of old age.

## What was measured first

Adults that cannot breed, in the plain test valley with its nine plants,
for about ten hours:

| Adults | Mean energy | Energy 0.9 or more | Energy under 0.2 | Fruit lying about |
|---|---|---|---|---|
| 4 | 0.93 | 75% of the time | 0% | 26 |
| 8 | 0.90 | 60% | 0% | 18 |
| 10 | 0.85 | 47% | 0% | 12 |
| 12 | 0.58 | 17% | 13% | 1 |
| 14 | 0.35 | not measured | 40% | 0 |

The valley feeds ten well and twelve badly. The fall is sharp, so a rule
that waits for hunger acts too late. "Energy 0.9 or more" falls steadily
long before that, so the rule uses it.

Nearly every creature that died of hunger was old: in its last ten hours,
slower than the young and beaten to the fruit.

## Done

**1. A mother recovers after laying only while she is well fed.** Her rest
of ten hours runs down only while her energy is 0.9 or more, at 1.7 times
the clock. While it is lower, rest comes back at 1.1 times the clock, never
past the ten hours she started with.

| She is well fed | Her rest takes |
|---|---|
| all the time | 6 hours |
| three quarters of the time, as with food to spare | 10 hours |
| half the time | 33 hours |
| less | 35 hours, the longest it can take |

The longest is there so that a crowded world still has a few young. Without
it a whole generation passed its fertile years without young, and the
valley died out when the old ones went.

**2. A young female comes into condition before her first young.** A child
that grows into an adult has half a mother's rest to get through, on the
same terms: about five hours with food to spare, up to seventeen in a
crowded valley. A creature put into the world full grown has no such wait.
Without this, the founders' young all had young of their own the moment
they came of age.

**3. `SimWorldKit::PlantMore`** makes the test valley richer: more fruit
plants over the Terraces and the Tangle, and a bed for every six.

**4. SimCheck's population check uses a richer valley and counts deaths of
hunger.** Nine more plants and six founders in the short run, eighteen more
and eight founders in the full run, which feeds about thirty. It now passes
only if no more than a quarter of deaths are of hunger, and hardly any
before the age of 70 hours.

## Results

**A valley that feeds about thirty, eight founders, three lifetimes (240
hours).** A probe, three seeds, the rule of fix 1 against the rule before:

| | Before | With fix 1 |
|---|---|---|
| Living at the end | 4, 20, 11 | 20, 18, 13 |
| Most at once | 36, 41, 37 | 33, 33, 34 |
| Died of old age | 43, 34, 44 | 49, 51, 41 |
| Died of hunger | 17, 32, 23 | 6, 7, 9 |
| Youngest to die of hunger | 46, 25, 68 hours | 78, 76, 74 hours |
| Time low on energy | 8%, 15%, 10% | 5%, 5%, 7% |

**The same valley with both fixes, SimCheck's full run, two seeds:** 20
and 27 living at the end, never more than 21 and 28. 29 and 44 died of old
age. One died of hunger in the first valley, past the age of 70 hours, and
none in the second. Creatures were low on energy 1.7% and 2.9% of the
time.

**A valley that feeds about twenty, six founders, 120 hours, three seeds,
both fixes:** the most at once was 19, 17 and 21. Deaths of hunger were 4 of
12, 0 of 9 and 2 of 12, none before the age of 70 hours. With fix 1 alone,
one of these went to 26 and lost 5 of 15 to hunger.

**The plain valley that feeds about ten, four founders, four lifetimes (320
hours):**

| | Before | Fix 1 alone | Both fixes |
|---|---|---|---|
| Valleys that died out | 0 of 3, and 1 of 2 in a probe | 1 of 3, and 2 of 3 in a probe | 0 of 2 |
| Died of hunger | 30, 22, 16 | 10, 9 in the two that lasted | 7, 4 |
| Died of old age | 14, 18, 19 | 26, 24 | 25, 26 |

The first two columns are SimCheck's old population check and a probe. The
last is the probe alone, on two seeds where the rule before lost 12 to
hunger in half the time, and 25.

**A well-fed pair** still has four or five children.

## What was tried and dropped

- **The urge to mate needing a full stomach and fading four times as fast
  as it builds.** Two of three valleys died out.
- **Old creatures needing less food.** Deaths of hunger fell only a little.

Both would have stopped breeding outright in a crowded valley, or left it
as it was. A rule that only slows it does better.

## What is still rough

- **A few still die of hunger.** With both fixes it was 1 of 74 deaths in
  the valleys of thirty, and up to 4 of 12 in a valley of twenty. They are
  old creatures in their last few hours.
- **Numbers still swing.** Founders are all the same age, so their young
  come in a wave and die in a wave. With fix 1 alone one large valley went
  from 28 to 8 and was climbing again at the end of the run. With both
  fixes the two large valleys ended at their highest.
- **A world of ten is fragile whatever the rule.** With three breeding
  females, chance alone can end it. The game aims at thirty.
- **The numbers of the rule are not genes yet.** They are the same for
  every creature and are not inherited.
- **The short run is slower.** The population check now takes about five
  minutes, so the short run takes about nine.

## Not done

- The Visual Studio build, `run-tests.ps1` and `run-checks.ps1` were not
  run. Nothing here has been built on Windows.
- The full run of all fourteen checks was not run on this branch. The
  population and breeding checks were run in full.
- The longer runs of four lifetimes were made only in the plain valley.
- The side-by-side of the rule before and after was made with fix 1 alone.
  The rule before was not run again in the valley of twenty.

## Build and tests

177 tests, 0 failed, with g++ 13 and clang 18 at -O2, with -Wall -Wextra
-Wpedantic -Wshadow -Wconversion as errors, with -fno-exceptions -fno-rtti,
and under the address and undefined-behaviour checkers with no reports. All
builds print the same lines. Three tests are new, and one was changed to
the new rest.

SimCheck's short run passes all fourteen checks and prints the same lines
with g++ and clang. The breeding check was run under the address and
undefined-behaviour checkers with no reports.

## Questions for the reviewer

1. **Is a rest of six to thirty-five hours within "about ten hours of
   play"?** It is ten with food to spare. The doc gives one number.
2. **Should a young female wait before her first young?** The doc does not
   say so. It is what stops the founders' young from overfilling the
   valley.
3. **Should the old go short of food first?** They do, because they are
   slow. The design could instead let an old creature need less, or let
   the young give way.
4. **Should a new world start with founders of different ages?** That
   would even out the waves.
