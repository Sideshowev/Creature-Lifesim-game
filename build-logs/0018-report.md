# Report: sim/0018-warning-signs

Built on `sim/0017-crowding`. There is no brief for this job. It takes up a
line the scope doc gives in Step 8:

> A creature close to death shows it: it walks slowly, rests often, and says
> its words for hunger or pain.

and what Step 3 decided: a creature can starve to death, "slowly and with
clear warning signs".

Before this job the slow part was there and the signs were not. Starving
takes four hours from full health, and the world posts a notice when a
creature is in trouble. Nothing in how the creature moved or spoke showed
it.

## Done

A creature is **weak** when its health is under a half, and wholly weak
when it has none left. `FCreature::GetWeakness` gives it as 0 to 1. Three
things follow. All three are done by its body, whatever its brain has
chosen.

**1. It walks slowly.** Down to 70% of its speed when wholly weak.

**2. It stops for breath.** After a stretch of walking it stands for three
seconds. The stretch is six seconds when wholly weak, twelve when half as
weak, and so on. Eating, pushing and the rest are not interrupted, only
walking.

**3. It calls out its hunger or its pain.** Whichever is worse, when that
is strong enough to speak of. Every fifteen seconds when wholly weak, every
thirty when half as weak. It says its name and its word for the need, or
babbles when it has no word. It does not stop what it is doing to call.
Creatures near it hear the words as they hear any others.

| Health | Walking speed | Walks, then stands | Calls every |
|---|---|---|---|
| 0.5 or more | full | does not stop | does not call |
| 0.375 | 92% | 24 s, then 3 s | 60 s |
| 0.25 | 85% | 12 s, then 3 s | 30 s |
| 0.125 | 77% | 8 s, then 3 s | 20 s |
| close to none | 70% | 6 s, then 3 s | 15 s |

For the game: `FCreatureCard::Weakness` and `bCatchingBreath`, and
`FUtterance::bCall` marks a call. The save file carries all of it.

## What was tried first, and why it was dropped

The first version leaned on the brain: a small push toward resting, and
toward speaking when it had been quiet for ten seconds. In a test with one
calm creature both worked. In hungry valleys neither showed: weak creatures
rested 50% of the time against 49% without the change, and chose to speak
no more often.

The reason is a finding of its own. In a valley short of food, **nearly
everything a weak creature could do scores badly**. Measured in four such
valleys before the change: when a weak creature's favourite act is anything
but eating, it scores about -2 (from -1.5 to -2.8, by act). For a healthy
creature in the same valleys the common acts score from -0.1 to -0.7. A
firmly taught trick scores 2 to 6. A push of a tenth changes nothing among
scores like those. See the first question below.

## What it costs a weak creature

Eighteen valleys each way: fourteen adults that cannot breed in the plain
test valley, which feeds ten, for thirty hours.

| | Without the signs | With them |
|---|---|---|
| Times a creature fell under half health | 82 | 63 |
| Recovered by itself | 52 | 30 |
| Died | 26 | 32 |
| Alive at the end, of 252 | 226 | 219 |
| While weak: metres walked an hour | 1,325 | 983 |
| While weak: bites an hour | 15.4 | 10.8 |
| While weak: share of time stopped for breath | 0% | 5.5% |
| While weak: times an hour it said something | 110 | 164, of them 54 calls |

A healthy creature in the same valleys walks about 1,440 metres an hour and
says something 52 to 69 times an hour. (The 110 is from six valleys, not
eighteen.)

So the signs show: a weak creature covers a third less ground than a
healthy one, stops about once a minute, and speaks up nearly three times as
often. They also cost it. Left alone it eats about a third less, and six
more died.

Six valleys of six old, well-fed creatures: the weak ones walked 493 metres
an hour against 792 without the signs, stood for breath 7.6% of the time,
and called 4 times an hour, because they were seldom hungry or in pain.

## Checked

- 179 tests, 0 failed, on g++ -O2 with every warning as an error and no
  exceptions or RTTI, on clang -O2 the same, and on g++ with the address
  and undefined-behaviour sanitizers: identical results, no sanitizer
  reports.
- SimCheck, short run: 14 of 14 on g++ and on clang, the same lines from
  both.
- SimCheck, the population check in full, **fails on this branch, and one
  of its two failures is older than this branch**:
  - Seeds 1 and 2. One valley was still growing when the check ended: a
    mean of 28.7 creatures in its last sixty hours against 16.8 in the
    sixty before, where the check allows 28.2. It peaked at 32 in a valley
    that feeds 30, with 6 hunger deaths in 37. The other valley passed, with
    23 living and 3 hunger deaths in 41.
  - Seeds 3 and 4. One valley **died out** after 190 hours: 19 hatched in
    all, and the last creatures died of old age. The other passed, with 17
    living.
  - The same seeds 3 and 4 on `sim/0017-crowding`, which is the branch
    before this one: the same valley died out there too, after 188 hours,
    and the other was down to 5 creatures and falling. The report for that
    branch had run seeds 1 and 2 only.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`. A full run of all 14 checks was not
repeated on this branch.

## Questions

1. **Hunger pangs seem to do harm in a famine.** A very hungry creature
   feels a pang every five seconds, a small punishment for whatever it is
   doing (added in `sim/0015-tuning` so that a habit cannot outrank eating
   for hours). In a valley short of food that punishes everything, looking
   for food included. The same eighteen valleys with pangs switched off:
   16 died where 32 did, and 48 of 68 recovered where 30 of 63 did. This
   branch changes nothing there. The next one takes it up.
2. **Should the signs cost the creature anything?** As built, a failing
   creature left alone is a little more likely to die, so the caretaker
   matters more. The other way is to make the signs for show only.
3. **A creature dying of old age with a full belly goes quietly.** It slows
   and stops for breath, and says nothing, because it is neither hungry nor
   in pain. Should it say something?
4. **Weak means under half health**, the same line as the in-trouble
   notice. Should the signs start earlier or later than the notice?
5. **A valley left alone can die out.** That is the finding above, and it
   is not from this branch. Nothing here looks into why. It needs its own
   job: the likely places to look are the rule from `sim/0017-crowding`
   that a mother recovers only while well fed, and the luck of how many
   females there are.
