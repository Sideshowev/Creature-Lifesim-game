# Brief 0101: build the simulation inside Unreal

- **Status:** open
- **Branch:** `job/0101-connect-simulation`, made from `sim/0035-unreal-jobs`
- **Depends on:** `sim/0035-unreal-jobs`
- **Unreal version:** 5.9

## Goal

The simulation core builds as an Unreal module called `SimCore`, and the game
module links to it. Nothing shows on screen yet. The module files were written
on a machine without Unreal, so this job is to build them and fix what the
build finds.

## Files

Only these files may be created or changed.

| File | New or existing | What goes in it |
|---|---|---|
| `CreaturesLifeSimGame/Source/SimCore/SimCore.Build.cs` | existing | Fix only what the build tool rejects |
| `CreaturesLifeSimGame/Source/SimCore/Private/SimCoreModule.cpp` | existing | Fix only what the compiler rejects |
| `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/CreaturesLifeSimGame.cpp` | existing | The startup check below |
| `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/MyClass.h`, `MyClass.cpp` | existing | Delete both. Nothing uses them |
| `build-logs/0101.txt`, `build-logs/0101-report.md` | new | Build output and your report |

Any other file in `SimCore` may be changed only to fix a compile error, one
line at a time, and every such change goes in the report with the exact error.

## What to build

1. Run the simulation tests first, with the test command in `AGENTS.md`. They
   have never been run on Windows since brief 0001. If any fails or does not
   compile, stop and report it. Do not go on.
2. Delete `MyClass.h` and `MyClass.cpp`.
3. In `CreaturesLifeSimGame.cpp`, replace the last line with a game module that
   runs a small world once and writes one line to the log:

   ```cpp
   #include "CreaturesLifeSimGame.h"
   #include "Modules/ModuleManager.h"
   #include "SimWorldKit.h"

   DEFINE_LOG_CATEGORY_STATIC(LogSimStart, Log, All);

   class FCreaturesLifeSimGameModule : public FDefaultGameModuleImpl
   {
   public:
   	virtual void StartupModule() override
   	{
   		FDefaultGameModuleImpl::StartupModule();
   		FWorld World(1);
   		SimWorldKit::BuildTestValley(World);
   		for (int Step = 0; Step < 100; ++Step)
   		{
   			World.Step();
   		}
   		UE_LOG(LogSimStart, Display, TEXT("Simulation core ready: %d areas, %d objects, %lld steps"),
   			World.GetAreaCount(), World.GetObjectCount(), static_cast<long long>(World.GetStepCount()));
   	}
   };

   IMPLEMENT_PRIMARY_GAME_MODULE(FCreaturesLifeSimGameModule, CreaturesLifeSimGame, "CreaturesLifeSimGame");
   ```

4. Build with the build command in `AGENTS.md`.
5. Start the project without a window and read the log:

   ```powershell
   & "<engine folder>\Binaries\Win64\UnrealEditor-Cmd.exe" "<project file>" -ExecCmds="Quit" -unattended -nullrhi -nosplash -stdout | Select-String "LogSimStart"
   ```

   Use the engine folder and project file that `AGENTS.md` names. It
   starts the editor without a window, loads the game module and quits. If it
   does not quit within ten minutes, stop it and use the log file under
   `CreaturesLifeSimGame/Saved/Logs/`. Never use a command that saves or
   changes packages.

## If the build fails

- **`FPSemantics` or `FPSemanticsMode.Precise` is not known:** search
  `ModuleRules.cs` in the engine source for the right name. Do not just delete
  the line: the simulation must use precise floating point. If there is no such
  setting, stop and ask.
- **A name of ours clashes with one of Unreal's:** stop and report both names.
  Do not rename anything.
- **A symbol is not found by the linker:** its declaration lacks `SIMCORE_API`.
  Add it there, as `SimApi.h` describes, and list it in the report.

## Do not

- Do not include any Unreal header in `SimCore`, other than in
  `SimCoreModule.cpp`.
- Do not change how the simulation works, and do not turn off a warning.

## Done when

- [ ] `run-tests.ps1` ends with `0 failed`, with at least 211 run, and `Result: Succeeded`.
- [ ] The Unreal build ends with `Result: Succeeded`.
- [ ] The log holds one `LogSimStart` line with 4 areas and 100 steps.
- [ ] `run-tests.ps1` still passes after your changes.

## Notes for the reviewer

- Any change inside `SimCore` beyond the two module files is read line by line
  and the tests are run again on Linux.
- The size table in `SimSaveFields.h` is skipped on Windows. That is expected.
