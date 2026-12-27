# Report: sim/0035-unreal-jobs

Built on `sim/0034-hungry-first`. The four Unreal jobs were read again, name by
name, before any model is sent to do them. No simulation code changed.

## Changed

- **New numbers: 0101 to 0104**, where they were 0032 to 0035. The old ones shared
  their numbers with simulation branches, so a job's report would have written
  over another one.
- **A command that could have changed files is gone.** Job 0101 checked the log
  with Unreal's resave tool, which rewrites assets. It now starts the editor
  without a window and quits.
- Job 0101 starts from this branch, not from `sim/0031-unreal-module`.
- Job 0103 says what to do if Unreal reports no mouse movement while the cursor
  shows.
- Job 0104 gives the exact form of `InputKey` in 5.9.
- `AGENTS.md` tells the agent to mark new functions with `SIMCORE_API`.

## Checked

- Every simulation name in the four jobs exists, and a small program that makes
  the main calls they make compiles and runs.
- `FPSemanticsMode.Precise` is used in just this way by an answer on Epic's own forum,
  and `InputKey` is as Epic's 5.9 reference has it. Report 0031 had called the
  first one unchecked.
- Every other Unreal name is still from memory. The jobs tell the agent to look
  each one up in the headers.
- **Still nothing built in Unreal.**

## Question

None.
