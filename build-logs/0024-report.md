# Report: sim/0024-views

Built on `sim/0023-gate-check`. There is no brief for this job. The scope
doc's Step 11 lists nine views of the running simulation and asks that a
test can start "from a fresh or saved world". Four of the views and the
saved start were still missing.

## Done

**Readings in `SimInspect`**, for the Unreal screens to draw later:

- `ReadGenome`: every gene and its value, with the same gene in the mother
  and in the father. A parent's gene shows only while that parent's body is
  in the world, because the life records keep no genes.
- `ReadBrain`: every brain cell in use, what it stands for, whether it took
  part in the last decision, whether it holds a born lesson, and how
  strongly it speaks for or against each action.
- `WriteDecision`: a decision as one plain line, such as
  "Hunger 0.62, looking at Fruit: Eat (1.24), over Wander (0.31)".

**A watch mode in SimCheck:**

    SimCheck --watch HOURS [--world FILE] [--creature ID] [--save FILE]

It runs a new test valley or a saved world, follows one creature and writes
seven files: the event log, the world graphs, the creature's twelve
chemicals every ten seconds, its decisions, its words, its brain and its
genes. Genes of every creature hatched during the run are written too.

The code that writes a run out moved from `SimCheckMain.cpp` to
`SimRunWriter.h`, so the checks and the watch mode share it.

## Checked

- 193 tests, 0 failed (3 new), on g++ -O2 with every warning as an error
  and no exceptions or RTTI, on clang++ -O2, and on g++ with the address and
  undefined behaviour sanitizers, with no sanitizer reports.
- SimCheck, short run: 15 of 15 on g++ and on clang, the same lines from both.
- Watching three hours, saving, and watching one more gives the same
  chemistry for the followed creature as watching four hours in one go. g++
  and clang write the same files.
- A missing creature and a file that is not a world are refused with a
  plain message.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`.

## Found on the way

**Two saves of the same world are not the same bytes.** The unused gaps
inside the saved structures hold whatever was in memory. Nothing reads them:
runs with that memory filled in two different ways came out the same. But a
save someone shares could carry stray bytes of the program's memory, so the
lasting save format should write each value by itself.

**A gentler crowding rule was tried and dropped.** Reports 0018 and 0019
left it open whether a mother's rest should always run down, only slower
when she is badly fed. Four valleys were run for three lifetimes each on
both rules:

| World seed | Hunger deaths, current rule | Hunger deaths, gentler rule |
|---|---|---|
| 803 | 14 of 53 | 16 of 52 |
| 805 | 4 of 43 | 9 of 47 |
| 806 | 8 of 42 | 3 of 36 |
| 807 | 4 of 49 | 10 of 49 |
| All | 30 of 187 | 38 of 184 |

No valley died out on either rule. The gentler rule is no better, so the
current rule stays.

## Question

**Should the life records keep each creature's genes?** Then the genome view
could show parents that died long ago, and the family log could go further
back. It would add about 8 kilobytes to a save for every creature that ever
lived.
