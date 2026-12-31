# Job 0315: lighter fur from a few steps away

## Done

- `G_Russet_Fur.uasset`, `G_Cream_Fur.uasset`: the three simpler levels start sooner and have somewhat fewer and
  thicker hairs. The nearest level keeps every hair.

## Not done

- The new look still takes more than the old one: 6.0 against 4.0 ms at 4 meters. It stays behind `-NewWembits`.

## Build

No code changed, so no full rebuild was made. The editor build passed before filming.

## Tested

- Card times in `0315.txt`, each from one run per setting, wembits standing about.
- Still pictures by day at 2 meters, before and after side by side: the fur is a little coarser after, hard to see
  at normal size. The final files were not compared enlarged at 4 and 6 meters; a trial with the same simpler
  levels was at 4 meters. Not looked at in moving film, by lamplight or at night.
- The 287 tests and the behavior checks were not run, as no code changed.
- The two files were searched for user names and folder paths: none.

## Questions

- While measuring, whole-frame times rose after the first setting of each run, in the old look too, while the card
  time hardly did. Frame times of later settings in one run are therefore not comparable with the first. `0308.txt`
  lists whole-frame times, and some of them may be affected. The card times here are the ones to go by.
