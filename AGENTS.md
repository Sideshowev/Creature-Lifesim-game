# Rules for the coding agent

You are writing code for one brief at a time. A reviewer reads every change
you make. Follow these rules exactly.

## Scope

- Do only what the brief asks. Change only the files the brief lists.
- If the brief seems wrong, incomplete, or impossible, stop. Write what you
  found under "Questions" in your report. Do not invent a solution.
- Do not rename, move, reformat, or "tidy" code the brief does not mention.
- Do not add plugins, modules, third-party libraries, or engine settings
  unless the brief names them.
- Never edit files in `briefs/` or `reviews/`.

## Two PCs, one game

Two PCs work on this game. The split keeps them from doing the same work twice.

- GSERVER takes the world: plants, fruit, toys, valley objects, buildings,
  speed and tests. Its branches start with `gserver/` and its briefs are
  numbered from 0201.
- The main PC takes the creatures: the wembit model, animation, moods, and the
  Snaggle. Its branches start with `job/` and its briefs are numbered from 0101.
- Whoever sets up a job fetches first, starts from the newest shared work on
  GitHub, and checks that no branch there already does the job.
- One branch for each job, and only one PC works on a branch.
- Each finished job is pushed as its own branch. Nothing is merged into `main`
  without the developer's yes.
- The repository is public. Put nothing private in it.

## When to stop

- Check your work only with the commands the brief and this file name. Write
  no tests, scripts, or programs of your own unless the brief asks for them. A
  reviewer does further testing.
- Create nothing outside the repo folder.
- Do not look for or install compilers or other tools. The test and build
  commands below find what they need.
- Once every check under "Done when" has passed, write your report, commit,
  and finish at once. Do not repeat a check that passed unless you changed
  code after it.
- Do not push, merge, or switch branches. The developer does that.

## Honesty

- Never say something works unless you ran it and saw it work.
- "It compiled" means the build command finished with no errors in this
  session. Save that build output to `build-logs/<brief number>.txt`.
- If the build fails and you cannot fix it in five attempts, stop and report
  the exact error text. Do not comment out code, stub functions, or delete
  tests to make an error go away.
- If you did not do part of the brief, say so plainly.

## Unreal C++

- Check that a class, function, or macro exists in the engine source for the
  project's Unreal version before you use it. Search the engine headers. Do
  not rely on memory: engine APIs change between versions.
- Every `UObject` pointer held as a member needs `UPROPERTY()` (or
  `TObjectPtr` with `UPROPERTY()`), or the garbage collector may free it.
- Use `UCLASS`, `USTRUCT`, `UFUNCTION`, `UPROPERTY` and `GENERATED_BODY()`
  correctly; the `.generated.h` include is the last include in a header.
- When you use a type from another module, add that module to the
  `.Build.cs` file and say so in your report.
- Follow Unreal naming: `A` actors, `U` objects, `F` structs, `E` enums,
  `I` interfaces, `b` prefix for booleans.
- Do not put per-creature work in `Tick` unless the brief says so. The game
  must run many creatures at once.
- No blocking calls, file access, or logging spam on the game thread in
  per-frame code.

## Simulation code

- Code under the simulation core (brain, drives, chemistry, genetics) is
  plain C++ with no Unreal includes, unless the brief says otherwise. It must
  build and pass its tests without the engine.
- Same inputs and same seed must give the same result. Take random numbers
  only from the generator the brief names.
- Simulation code lives in `CreaturesLifeSimGame/Source/SimCore/` (`Public/`
  for headers, `Private/` for `.cpp` files). Its tests live in
  `CreaturesLifeSimGame/Source/SimCoreTests/`; `SimTest.h` there shows how to
  write one.
- Call the simulation from the game thread only. A creature is about 110 KB,
  and loading a world needs about 250 KB of stack, more than Unreal's task
  threads have.
- No exceptions and no RTTI in simulation code. Unreal builds without them.
- Mark every new public class and function of the simulation core with
  `SIMCORE_API`, as `SimApi.h` describes. Without it Unreal's linker does not
  find it.
- If you add a field to a structure that is saved with the world, follow the
  steps at the top of `SimCore/Private/SimSaveFields.h`. Never move or remove a
  field listed there.
- Test command (PowerShell, from the repo root):

  ```powershell
  powershell -NoProfile -ExecutionPolicy Bypass -File "CreaturesLifeSimGame\Source\SimCoreTests\run-tests.ps1"
  ```

  It builds the simulation core without Unreal and runs every test. It passed
  when the output ends with `Result: Succeeded`. Warnings are errors.

## Build

- The project is `CreaturesLifeSimGame/CreaturesLifeSimGame.uproject`, on
  Unreal Engine 5.9. Engine source and headers are under
  `C:\Users\TheGr\Epic Games\UE_5.9\Engine`.
- Build command (PowerShell, one line):

  ```powershell
  & "C:\Users\TheGr\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" CreaturesLifeSimGameEditor Win64 Development "-project=D:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex
  ```

- The build passed when its output ends with `Result: Succeeded`.
- The Unreal editor must be closed while you build. If the output says
  "Unable to build while Live Coding is active", stop and ask the developer
  to close the editor. Do not close it yourself.
- Build after every meaningful change, not only at the end.
- To start the editor without a window and have it close by itself, use
  `-ExecCmds="QUIT_EDITOR"`. The editor ignores `-ExecCmds="Quit"` and never
  closes.

## Your report

End every job by writing `build-logs/<brief number>-report.md` with:

1. **Done:** what you changed, file by file.
2. **Not done:** anything in the brief you skipped, and why.
3. **Build:** the command you ran and whether it passed.
4. **Tested:** what you ran and what you saw. Write "not tested" if you did not.
5. **Questions:** anything unclear or that you had to assume.

Then commit with the message `job <brief number>: <short description>`.
