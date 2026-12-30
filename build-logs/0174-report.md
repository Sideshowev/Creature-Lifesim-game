# Report 0174: the moods in ordinary play

## Done

- `SimWembitActor.cpp`: the body language now goes by the mood on the face, which does not flicker.
  Measured in the simulation up to hour 10.4 (39 hours of waking life of all wembits together): of 268 times that one
  was bored, 86 lasted less than a second, mostly because something new caught its eye. The bored rocking stopped and
  started with that. The face already kept a mood for three seconds.

## Correction to 0171 and 0172

- The reports of those two jobs say that the wembits in the films were grown, and that two of them were children. That
  is wrong. They were all babies: the script stopped the world before the game had worked out their age. Filmed again
  here with the right ages. The moods filmed show on children and on
  grown wembits as well, so the code did not need a change. One is still open: hungry on a grown one, see below.

## Not done

- The flicker was not measured again after the change. That it is gone follows from the three seconds.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings,
  all C4251. The output is in `build-logs/0174.txt`.

## Tested

- All 274 tests: 0 failed.
- Filmed live: the Snaggle warns a wembit that then runs off. It rears up without touching it and turns after it. And
  two warnings with the wembit held in its place by the script: it rears up twice, stamps, and charges from all fours.
  From the follow camera's distance too, but that was at night, so those pictures are dark.
- Filmed with the world paused: seven of the eight moods on grown wembits (all but hungry); sleepy, hurt, scared, hungry and bored on children.
- Not seen: a grown hungry wembit that rubs its belly. In both films it was about to eat when the world stopped, and
  stayed that way. A child and a baby do rub theirs.
- Not tested: babies in the hour after they hatch, in ordinary play.
- The 16 behaviour checks were not run, because the simulation is the same as in 0168.

## Questions

- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
