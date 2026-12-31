# Job 0320: an empty hand is a small closed paw

## Done

- `SimWembitAnim.cpp`: `RestFingers` turns the fingers next to each other and closes them a little; running, they
  make a loose fist. It works on all three bodies and in every pose.

## Not done

- The gap between palm and fruit was not measured again. The change moves only fingers, not palms, and a hand that
  holds fully sets its fingers anew.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0320.txt`.

## Tested

- 287 tests, 0 failed.
- Pictures of the new bodies walking, running, standing, waving, cheering, stretching and scolding, and of the
  cream one eating with the fruit in both hands. The old body waving, cheering, stretching and standing; not running.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
