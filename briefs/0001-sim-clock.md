# Brief 0001: sim clock

- **Status:** open
- **Branch:** `job/0001-sim-clock`
- **Depends on:** nothing
- **Unreal version:** 5.9 (this job uses no Unreal code)

## Goal

A clock that turns real frame time into whole simulation steps of a fixed
length. The whole simulation will be stepped by this clock, so creatures behave
the same on a fast or a slow PC, and the game can pause with a full stop.

## Files

Only these files may be created or changed.

| File | New or existing | What goes in it |
|---|---|---|
| `CreaturesLifeSimGame/Source/SimCore/Public/SimClock.h` | new | The `FSimClock` class declaration |
| `CreaturesLifeSimGame/Source/SimCore/Private/SimClock.cpp` | new | The `FSimClock` member functions |
| `CreaturesLifeSimGame/Source/SimCoreTests/SimClockTests.cpp` | new | The tests listed under "Tests to write" |
| `build-logs/0001.txt` | new | Output of the last test run and the last Unreal build |
| `build-logs/0001-report.md` | new | Your report |

Do not change `SimTest.h`, `TestMain.cpp` or `run-tests.ps1`.

## What to build

This is simulation-core code: plain C++20, no Unreal includes, no Unreal types.
Use only the C++ standard library. Do not use exceptions or RTTI.

### `SimClock.h`

```cpp
#pragma once

#include <cstdint>

// Turns real time into whole simulation steps of a fixed length.
class FSimClock
{
public:
	// Simulation steps in one second of play time.
	static constexpr std::int32_t StepsPerSecond = 20;

	// Length of one step, in seconds. 0.05.
	static constexpr double StepSeconds = 1.0 / StepsPerSecond;

	// The most steps one call to Advance may return.
	static constexpr std::int32_t MaxStepsPerAdvance = 5;

	// Adds real time and returns how many steps the simulation must run now.
	// The returned steps are already counted in GetStepCount().
	std::int32_t Advance(double RealDeltaSeconds);

	void SetPaused(bool bInPaused);
	bool IsPaused() const;

	// Total steps since the world was created.
	std::int64_t GetStepCount() const;

	// Play time in seconds: GetStepCount() * StepSeconds.
	double GetPlaySeconds() const;

	// Used when a saved world is loaded. Sets the total step count and
	// throws away any stored part-step.
	void RestoreStepCount(std::int64_t InStepCount);

private:
	std::int64_t StepCount = 0;
	double Accumulator = 0.0;
	bool bPaused = false;
};
```

### Behaviour of `Advance(RealDeltaSeconds)`

Do these in order:

1. If the clock is paused, return 0. Do not change `Accumulator` or `StepCount`.
2. If `RealDeltaSeconds` is not greater than 0, return 0 and change nothing.
   Write the test as `!(RealDeltaSeconds > 0.0)` so that NaN is also caught.
3. Add `RealDeltaSeconds` to `Accumulator`.
4. Set `Steps` to 0. While `Accumulator >= StepSeconds` and
   `Steps < MaxStepsPerAdvance`: subtract `StepSeconds` from `Accumulator` and
   add 1 to `Steps`.
5. If `Steps == MaxStepsPerAdvance`, set `Accumulator` to 0. The clock fell
   behind; the backlog is dropped, so the simulation slows down instead of
   trying to catch up.
6. Add `Steps` to `StepCount`. Return `Steps`.

### Behaviour of the other functions

- `SetPaused(bInPaused)`: stores the flag. Changes nothing else. Time that
  passes while paused is never counted later.
- `IsPaused()`: returns the flag.
- `GetStepCount()`: returns `StepCount`.
- `GetPlaySeconds()`: returns `static_cast<double>(StepCount) * StepSeconds`.
- `RestoreStepCount(InStepCount)`: if `InStepCount` is below 0, use 0. Set
  `StepCount` to it. Set `Accumulator` to 0. Do not change the paused flag.

### Tests to write

In `SimClockTests.cpp`, include `"SimTest.h"` and `"SimClock.h"`. Write one
`SIM_TEST` for each row, with exactly these names. Use `SIM_CHECK` for every
expected value. `SimTest.h` shows the pattern.

| Test name | Steps | Expected |
|---|---|---|
| `Clock_StartsAtZero` | Make a clock | `GetStepCount() == 0`, `IsPaused() == false`, `GetPlaySeconds() == 0.0` |
| `Clock_OneStep` | `Advance(0.05)` | returns 1; `GetStepCount() == 1` |
| `Clock_KeepsPartSteps` | `Advance(0.03)`, then `Advance(0.03)`, then `Advance(0.045)` | returns 0, then 1, then 1; `GetStepCount() == 2` |
| `Clock_SeveralSteps` | `Advance(0.125)`, then `Advance(0.03)` | returns 2, then 1; `GetStepCount() == 3` |
| `Clock_CapsSteps` | `Advance(10.0)`, then `Advance(0.03)` | returns 5, then 0; `GetStepCount() == 5` |
| `Clock_ZeroAndNegative` | `Advance(0.0)`, then `Advance(-1.0)` | both return 0; `GetStepCount() == 0` |
| `Clock_NaN` | `Advance(std::nan(""))`, then `Advance(0.05)` | returns 0, then 1 |
| `Clock_Paused` | `SetPaused(true)`, `Advance(1.0)`, `SetPaused(false)`, `Advance(0.03)` | `IsPaused()` is true after the first call; both `Advance` calls return 0; `GetStepCount() == 0` |
| `Clock_Restore` | `Advance(0.03)`, `RestoreStepCount(72000)`, `Advance(0.03)` | after restore `GetStepCount() == 72000` and `GetPlaySeconds() == 3600.0`; the last `Advance` returns 0 |
| `Clock_RestoreNegative` | `RestoreStepCount(-5)` | `GetStepCount() == 0` |

`std::nan` needs `#include <cmath>`.

## Do not

- Do not include any Unreal header, and do not use `int32`, `FString`,
  `TArray` or any other Unreal type. Use `std::int32_t` and `std::int64_t`.
- Do not add a `.Build.cs` file or change the `.uproject` file. Connecting the
  simulation core to Unreal is a later job.
- Do not add day and night, speed controls or anything else to the clock.
- Do not change the constants. 20 steps per second is the design value.
- Do not touch `MyClass.h` or `MyClass.cpp`.

## Done when

- [ ] The simulation tests pass. Run this from the repo root:

  ```powershell
  powershell -NoProfile -ExecutionPolicy Bypass -File "CreaturesLifeSimGame\Source\SimCoreTests\run-tests.ps1"
  ```

  The output ends with `SimCore tests: 10 run, 0 failed` and
  `Result: Succeeded`.
- [ ] The Unreal build command in `AGENTS.md` still ends with
  `Result: Succeeded`. (It does not compile these files yet. This check only
  proves nothing else was broken.)
- [ ] `build-logs/0001.txt` holds the full output of both commands.
- [ ] `build-logs/0001-report.md` is written, as `AGENTS.md` describes.

## Notes for the reviewer

- Claude builds and runs the tests itself with the same script.
- First look: `Advance` follows the six steps in order, the cap drops the
  backlog, and nothing accumulates while paused.
- No Unreal includes or types anywhere in the three source files.
- 20 steps per second is Claude's proposal. The scope doc fixes "one clock at a
  fixed rate" but names no rate. One day of play is one hour, so a day is
  72,000 steps.
