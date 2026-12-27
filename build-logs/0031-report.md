# Report: sim/0031-unreal-module

Built on `sim/0030-play-session`. No brief. The simulation could not be used
from Unreal yet: it was not a module, and nothing in it was marked as usable
from another module.

## Done

- **`SimCore` is an Unreal module:** `SimCore.Build.cs`, `SimCoreModule.cpp`
  (empty without Unreal), an entry in the project file, and the game module
  depends on it. It asks for precise floating point, so a world runs the same
  way in the game as in the tests.
- **`SimApi.h`** and `SIMCORE_API` on every public class and function. Unreal
  gives the mark its meaning. Without Unreal it means nothing.
- **`FPlaySession::PickAt`** says what is under the mouse, so the Unreal side
  only has to find where the mouse meets the ground.
- **Four briefs for the first Unreal jobs:** 0032 builds the simulation inside
  Unreal, 0033 shows the valley in plain shapes, 0034 adds the camera and the
  hand, and 0035 adds typing, the wembit card and notices.
- `run-tests.ps1` builds with optimisation. Without it the 209 tests took two
  minutes and twenty seconds here.

## Checked

- 209 tests, 0 failed (1 new), on g++ -O2 with every warning as an error and
  no exceptions or RTTI, on clang++ -O2, and on g++ with the address and
  undefined behaviour sanitizers, with no sanitizer reports.
- The core was also built as a library of its own, with everything hidden but
  what is marked. The tests and SimCheck link to it and pass, so nothing they
  use lacks its mark.
- SimCheck, short run, g++: 15 of 15, with the same lines as before.
- The start of the valley in brief 0033 was run here for its hatching times.

**Nothing Unreal was built.** The module files, the project entry, the changed
line in `run-tests.ps1` and every line of Unreal code in the briefs are written
from the documentation and from memory. Brief 0032 is there to find what is
wrong with them, before anything is built on top.

## Question

None. The jobs can start on any machine with Unreal 5.9 and Visual Studio.
