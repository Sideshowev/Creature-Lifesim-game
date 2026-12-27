# Report: sim/0023-gate-check

Built on `sim/0022-faster-sight`. There is no brief for this job. It checks
that the gates from `sim/0021-doors` do what the scope doc wants of them:
"reaching them takes teaching".

## Done

A fifteenth check in SimCheck, `--only gate`. One ordinary adult wembit
stands on the Terraces near the gate of a sealed hall. The caretaker's hand
stays at the gate and points at it. Each pupil is tried twice, from the same
start:

- **Taught:** the hand also scratches it each time it is seen pushing the
  gate.
- **Not taught:** the hand only points.

It passes when at least nine in ten taught pupils open the gate within two
hours of play, and at most half as many untaught ones do.

## What it found

| Forty pupils (the full run) | Opened it within two hours | Time taken |
|---|---|---|
| Taught | 40 | 1 minute on average, 28 at most, 3 scratches |
| Not taught | 6 | about 88 minutes on average |

So a caretaker can do it, with nothing but what the hand can do. Most of
the wait is for the wembit to try pushing the gate for the first time.
After that, three scratches are enough to see it through the four pushes.

One thing a trial showed: a caretaker who also scratches the wembit for
merely looking at the gate teaches it to look. Twelve of twelve still
opened the gate, but after 20 minutes on average against 5.

## Checked

- 190 tests, 0 failed, on g++ -O2 with every warning as an error and no
  exceptions or RTTI. The simulation itself is unchanged from
  `sim/0022-faster-sight`, where they also ran on clang and under the
  sanitizers.
- SimCheck, short run: 15 of 15 on g++ and on clang, the same lines from
  both. The other 14 are as before.
- The gate check alone in full, seed 1, and short on seeds 1 to 3: passes.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`.

## Question

**Is about a minute too easy?** The gate takes four pushes in a row. More
pushes would ask for a firmer habit. The number is one line in
`SimWorldKit::AddToolTypes`.
