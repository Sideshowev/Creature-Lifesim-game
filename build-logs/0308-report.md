# Job 0308: fur and bodies from afar

## Done

- `G_Russet_Fur`, `G_Cream_Fur`: four levels of fur. The smaller a wembit is on the screen, the fewer and
  thicker its hairs.
- `SK_Russet`, `SK_Cream`: four levels of body, each with about half the points of the one before. The seven
  face shapes are kept.
- A valley of 24 takes 9.0 ms a picture instead of 11.7 at 4 meters, and 6.5 instead of 10.6 at 10 meters.

## Not done

- Very close up, with many wembits filling the screen, it still takes 13.4 ms. The fur needs its full detail there.
- The new look still takes about twice as long as the old one at 4 meters.

## Build

No code changed, so no full rebuild was made. The editor build passed before filming.

## Tested

- Frame times in `0308.txt`, measured in the running game with wembits standing still.
- Filmed from 1.6 to 6.5 meters: no change of level could be seen in still pictures. Not tested in moving film.
- Filmed again by day, by lamplight and at night after the files were cleaned. Pale fur has slightly more grain
  at night than before.
- The 287 tests and the behavior checks were not run, as no code changed.
- The model files were searched for user names and folder paths: none in the changed files.

## Questions

- The two body files grew to 75 and 79 MB. They are kept in Git LFS, which has a total allowance on GitHub, so
  they should not be saved again more often than needed.
