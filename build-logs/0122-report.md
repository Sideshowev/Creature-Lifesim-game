# Report 0122: a tree house with a ramp

## Done

- `SimWorld.h/.cpp`, `SimSaveFields.h`: an area has a floor height and a slope,
  saved with the world. `GetFloorHeight` gives the height at a place. The new
  sizes in the table for 64-bit Linux were worked out by hand.
- `SimOpenValley.h/.cpp`: a ramp 9 m long, a deck and a room, 2.4 m up, south of
  the south meadow. One plant moved from that meadow to the deck. One more bed
  and one more toy, both in the room.
- `SimPlay.h`: `GetWorld`, so the game can ask for heights.
- `SimTreeHouseActor.h/.cpp`: planks, railings, posts, trunk, boughs and leaves.
  The local model wrote the first version. Claude rewrote the railings, posts and
  tree, and corrected the sizes and the distance from the camera.
- `SimValleyActor.h/.cpp`, `SimPlayerController.cpp`, `SimHud.cpp`,
  `SimLampActor.h/.cpp`, `SimCottageActor.h/.cpp`: everything stands on its own
  floor, and the hand finds the nearest floor in the line of sight.
- `SimGameMode.cpp`: puts the tree house in the level.
- `SimOpenValleyTests.cpp`: two new tests, and new counts in two others.

## Not done

- Everything is still a plain shape. Walking up is no slower than on the flat.

## Build

`Rebuild.bat`: `Result: Succeeded`. 102 warnings, 0 of them not C4251.
After it only a comment in `SimOpenValley.cpp` changed, and `Build.bat` passed again.

## Tested

- `run-tests.ps1`: 228 run, 0 failed.
- Where it stands, in trials of 24 hours of play (24 game days). Beside the
  north meadow no wembit reached the room in 4 trials, and with a plant on the
  deck only one did in each of 2 trials of sixteen. Beside the south meadow with
  the plant, 4 to 6 of a family of six went up (6 trials), and 13 or 14 of
  sixteen (6 trials). Nobody died. Lowest health 0.94.
- They pass through more than they stay: a visit to the room lasts one to two
  minutes, and the room holds under 1% of their time.
- In the game, `0122.png`: whole at noon, open from near by, wembits on the ramp,
  the deck and in the room (put there by the test), the camera following one in
  the room, and midnight. Aiming found the deck, the ramp and the meadow, and
  nothing beside the ramp. One frame took 3.9 ms with nine wembits.
- Not tested: a real mouse and keyboard, carrying a thing up with the hand, a
  world saved by an older build, and Linux.

## For you to try

Fly south from the first view, past the second cottage, and round the tree.

## Questions

None.
