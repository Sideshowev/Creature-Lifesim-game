# Report 0184: dark fur

## Done

- `SimWembitActor.cpp`: `NotBlack`, and lighter markings on dark coats, in `Dress`.

## What was wrong

- By day dark coats looked good already: fur, shape and eyes were clear.
- Markings were always 0.9 times as light as the coat, so on a dark one they could not be seen.
- By night a rich brown or blue was nearly black, and the face was lost in it. Such a color is far darker to the eye than a
  grey with the same gene.

## Not done

- No material was changed, so there is nothing about this that is missing from the commit.
- A dark blue wembit at night, away from a lamp, is still very dark. It is a little clearer than before.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0184.txt`.

## Tested

- All 279 tests: 0 failed.
- Filmed before and after with the world paused: a light one beside a grey, a brown and a blue one, each as dark as the gene
  goes, in sun, in shade, from the follow camera, by lamp and at night. The colors were set by the script. Judged from still
  pictures by the one who made it.
- The 16 behaviour checks were not run, because the simulation is the same as in 0183.
- 12 new games of 85 hours: of 213 wembits none was darker than 0.70, the lightness of the darkest starter. The change begins
  below 0.68, so in the first 85 hours of a game a player does not see it yet.
- Not filmed: a dark one that has grown old.

## Questions

- Should one of the five starters be truly dark? Without that a dark coat takes many generations of small mutations.
- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
