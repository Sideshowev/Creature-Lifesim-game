# Job 0306: more egg thefts, and a dark starter

## Done

- `SimSnaggle.cpp`: after it took an egg, the Snaggle waits 10 minutes before it takes another, where
  it waited an hour. Nothing else about it changed.
- `SimGenome.cpp`: the third starter (hearty and shaggy) has a dark brown coat, lightness 0.5 where it was 0.7.
- `SimWembitActor.cpp`: on the new russet body a dark coat is dark chocolate with a silvery belly. It
  went only part of the way to the color in the genes, and looked russet like the others.

## Not done

- An egg is not taken every 2 to 3 hours, but about every 4.5 hours. There are too few eggs for more:
  about 13 are laid from hour 22 to 100, each lies for an hour, and most are taken already.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`), as in a fresh copy. 125 warnings,
all C4251 as before. Output in `0306.txt`.

## Tested

- 287 tests, 0 failed. 16 behavior checks, 0 failed. There is no Snaggle in the behavior checks.
- New games of 100 hours, 12 before and 12 after. Eggs taken for each game: 10.4 before, 17.2 after. Many of
  them are the same egg again, after somebody had won it back. Blows struck: 65 before, 58 after.
- With the dark starter, 50 of 229 wembits in 12 games had a dark coat. Before there were none.
- Filmed by day from two sides, by lamplight and at night, in the old look and the new one. The last
  change of the color was filmed in the new look only, and does not touch the old one.

## Questions

- More thefts would need more eggs, or eggs that lie longer before they hatch.
