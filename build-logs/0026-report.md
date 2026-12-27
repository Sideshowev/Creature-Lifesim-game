# Report: sim/0026-lasting-saves

Built on `sim/0025-steady-minds`. There is no brief for this job. The scope
doc gives a player one save per world with no going back, so a save has to
survive updates to the game. The save from `sim/0010-saving` did not: it was
the structures as they stood in memory, and any new field made every older
save unreadable.

## Done

- **Every field is written by itself.** `SimSaveFields.h` lists the fields
  of each saved structure once, and the same list serves writing and reading.
- **An older save still loads.** Each structure has its length in front. If
  it was saved before a field was added, that field keeps its starting value.
- **A later save is refused**, with `WrongBuild`, instead of being read with
  something missing.
- **A forgotten field stops the build.** On 64-bit Linux the build checks
  the size of every saved structure against a table. The message says what
  to do: add the field at the end of its list, then update the size.
- **The same world always gives the same bytes.** The old save also carried
  stray bytes of memory from the gaps between fields. The new one holds
  nothing but the world.

| Thirty young wembits | Old save | New save |
|---|---|---|
| Size | 3.18 MB | 0.47 MB |
| Time to save | 8.0 ms | 1.9 ms |
| Time to load | 7.5 ms | 6.1 ms |

It is smaller because only the brain cells, genes and words in use are
written. A save grows as wembits learn.

## Limits

- Saves from before this branch cannot be loaded. There is no game yet, so
  no player has one.
- A new kind of object, action, chemical or drive still makes older saves
  unreadable, because a brain's links are numbered by those lists. The scope
  doc fixes all four lists. If one ever grows, the loader needs a step that
  renumbers the links.
- A field must never be taken out of a list or moved. `SimSaveFields.h` says
  what to do instead.
- The size table is not checked on Windows, where the sizes have not been
  measured.

## Checked

- 199 tests, 0 failed (3 new), on g++ -O2 with every warning as an error
  and no exceptions or RTTI, on clang++ -O2, and on g++ with the address and
  undefined behaviour sanitizers, with no sanitizer reports.
- One test takes the newest rule out of a save, as an older save would have
  it, and the world still loads and runs on the same. One damages lengths
  inside saves whose sum is right, and nothing reads past the end.
- SimCheck, short run: 15 of 15 on g++ and on clang, with the same lines as
  on `sim/0025-steady-minds`.
- A valley run for four hours, and the same valley saved after three hours by
  the g++ build and carried on for one by the clang build, end in the same
  save, byte for byte.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`.

## Question

None.
