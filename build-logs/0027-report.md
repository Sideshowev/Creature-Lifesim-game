# Report: sim/0027-watch-page

Built on `sim/0026-lasting-saves`. There is no brief for this job. The watch
mode wrote seven plain files, which are hard to follow by eye.

## Done

`SimCheck --watch HOURS` now also writes `watch-page.html`. It is one file
that opens in any browser and needs no connection. It shows:

- **The valley from above**, with every wembit, plant, toy and hazard, and a
  play button that runs the hours back at a chosen speed.
- **The wembit it follows**: its six drives at that moment, and what it is
  doing and why, in one line.
- **Its chemistry**: twelve small graphs over the run.
- **Its log**: every decision, and the big moments of the valley.
- **Its brain**: each cell in use, what it stands for and which actions it
  speaks for or against.
- **Its words, its genes beside its parents', the areas and the hourly
  counts.**

The page is a tool for making the game. It is no part of the game itself.

## Checked

- The simulation is untouched, so the 199 tests stand as on
  `sim/0026-lasting-saves`. SimCheck passes 15 of 15 on g++.
- g++ and clang build it with every warning as an error and write the same
  page for the same valley.
- The page of a three hour run (1.4 MB) was run in a test harness that acts
  as a browser: moving through the run, playing, and pointing at things gave
  no errors, and the map and the graphs came out as they should.

**The layout has not been seen in a real browser.** The harness runs the
page but does not lay it out.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`.

## Question

None.
