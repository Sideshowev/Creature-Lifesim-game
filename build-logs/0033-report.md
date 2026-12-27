# Report: sim/0033-new-game

Built on `sim/0032-safe-loading`. No brief. Every check so far put grown
creatures in the valley. Nobody had run what a player really starts with: six
eggs.

## Done

- **A sixteenth check, "A new game"** (`--only newgame`). Six starter eggs are
  laid in the Cradle as the game does it, through the play session, and nobody
  helps. They must all grow up and have young. The short run is one game of 40
  hours. The full run is four games of 100 hours and also wants grandchildren.

## Found

- **A new game lasts.** In the full run all four games had 17 to 20 living after
  100 hours, 10 to 14 of those that hatched were grandchildren, and none of the
  first six died before the age of 70 hours. Seven more games run the same way
  by hand had 9 to 19 living.
- **The first egg comes 23 to 24 hours of play in.** That follows from the
  slow breeding the design asks for. For a player it means about a day of play with the
  same six before anything is born.

## Checked

- SimCheck, short run, g++: 16 of 16. The other 15 give the same lines as
  before. The new one, short run, on clang++ too, with the same result.
- The simulation itself is unchanged, so the 209 tests were not run again.
- Not checked: the Windows compiler and the Unreal build.

## Question

Is about 24 hours of play before the first new egg right, or should a new game
start with some of its eggs further along?
