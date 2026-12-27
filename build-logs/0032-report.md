# Report: sim/0032-safe-loading

Built on `sim/0031-unreal-module`. No brief. (Brief 0032 is another thing: the
first Unreal job.) A review of the newest code with two random testers, which
found one real fault.

## Found

- **An altered save could crash the game.** A save damaged by accident was
  already refused, because its sum no longer fits. One changed on purpose, with
  the sum put right, was believed: a wrong area or type number sent the
  simulation outside a list. That matters once players hand saves to each
  other.
- **The play layer held.** A random player moved, pressed, let go, paused, typed
  and named through 816,000 frames, with bad frame times and made-up ids mixed
  in. No memory error, and every rule checked stayed true: carried things agree,
  everything has a place to be drawn, and a save loads back the same.
- A wembit can stand up to 2 centimetres past the edge of its area for one step
  while it crosses into the next. It does no harm, so it stays.

## Done

- Every number read from a save must be a real number no larger than a hundred
  million, every enum must be a value the game has, and every index, kind and
  count must fit its list. A save that breaks this is refused as damaged, and
  the world that was running is left alone. The limits are far beyond play: a
  hundred million seconds is 27,000 hours.
- `SimSaveFields.h` says how to keep this up when a field is added. An enum
  that was forgotten does not compile. A forgotten index is not caught.
- The old test that only loaded nonsense saves now also runs those that load.
- Four comments in `SimWorld.h` and `SimWorld.cpp` had drifted away from what
  they describe, and are back in place.

## Checked

- 209 tests, 0 failed, on g++ -O2 with every warning as an error and no
  exceptions or RTTI, on clang++ -O2, and on g++ with the address and undefined
  behaviour sanitizers, with no sanitizer reports.
- The new test crashes with the old loader, as it should.
- About 170,000 altered saves, loaded with the sanitizers on. About half were
  refused. The rest ran for three seconds of play each, with no crash.
- SimCheck, short run, g++: 15 of 15, with exactly the same lines as before.
- Not checked: the Windows compiler and the Unreal build.

## Question

None.
