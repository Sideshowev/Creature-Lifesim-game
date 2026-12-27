# Report: sim/0022-faster-sight

Built on `sim/0021-doors`. There is no brief for this job. The scope doc
asks for about 30 creatures running smoothly on a mid-range PC, and every
check in this repo waits on how fast the simulation runs.

## Done

Nearly two thirds of the simulation's time went on one question: can this
creature see that thing? It is asked for every creature and every thing in
every step, and each answer worked out an angle, which is slow.

- How far the thing lies along the way the creature faces settles nearly
  every case. The angle is worked out only for a thing within a hair of the
  edge of what the creature can see.
- Sight and reach ask the same two things first: is it close enough, and is
  there a way through. The senses now ask once and use the answer for both.

`FWorld::CanSee` takes the same arguments and gives the same answers.

## What it does

One hour of play with 25 creatures to start with, in the valley for
thirty, on the machine these reports use:

| | Before | After |
|---|---|---|
| Processor time | 7.3 s | 2.3 s |

**Nothing a creature does has changed.** The bench gives the same result to
the last digit, and all 14 checks print the same lines as before.

## Checked

- 190 tests, 0 failed, on g++ -O2 with every warning as an error and no
  exceptions or RTTI, on clang -O2 the same, and on g++ with the address
  and undefined-behaviour sanitizers: identical results, no sanitizer
  reports. The new test compares sight with the angle in 60,000 cases, half
  of them within a hair of the edge.
- SimCheck, short run: 14 of 14 on g++ and on clang. Apart from the speed
  check's timing, every line is the same as on `sim/0020-kit` and
  `sim/0021-doors`.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`.
