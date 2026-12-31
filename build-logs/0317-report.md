# Job 0317: a wave beside the head, not across the face

## Done

- `SimWembitAnim.cpp`: to wave, cheer, scold and stretch, the upper arm, the lower arm and the hand are turned until
  they point in a given direction beside the head. The fixed turns for these four are gone. Only joints turn.

## Not done

- The other motions of the arms still use fixed turns.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0317.txt`.

## Tested

- 287 tests, 0 failed.
- Pictures from four sides of each of the four actions, on one wembit each: waving and cheering on the russet and
  the old body, scolding on the cream and the old one, stretching on the russet and the old one. The hands are beside
  the head and no hand lies on the face. Seen from the side, an arm can still pass before an eye.
- Not looked at: the cream one waving, cheering and stretching with the new arms, and any of them in moving film.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
