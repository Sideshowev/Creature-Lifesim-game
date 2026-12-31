# Job 0302: tired wembits keep to their beds

## Done

The branch `fix/settle-in-bed` is merged on top of job 0301, with its test and its review
of jobs 0157 to 0193. There were no conflicts and nothing in it was changed. A tired wembit
that has set its mind on a bed keeps to it for 20 seconds, unless it gets hungry.

## Not done

What the review lists under "Left": wembits that are not tired turn back a lot too, and
`ShownThings` in `SimValleyActor` is not emptied for a new world.

## Build

A full rebuild passed. 125 warnings, all C4251 as before. Output in `0302.txt`.

## Tested

282 tests and all 16 behavior checks: 0 failed. Not filmed in the game.

## Questions

None.
