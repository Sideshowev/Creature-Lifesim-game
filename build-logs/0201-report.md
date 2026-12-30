# Report 0201: fruit bushes, fruit and toys

The local model ran for its full 45 minutes and wrote no files. Claude, the
reviewer, wrote this code, so nobody else has reviewed it.

## Done

- `SimGrowthActor.h/.cpp` (new): bushes, the fruit that is growing, fruit, made
  food and toys. Bushes are placed once for each world, the rest every frame.
- `SimValleyActor.cpp`: no longer draws plants, fruit, made food and toys.
- `SimGameMode.cpp`: spawns the new actor.
- `CreaturesLifeSimGame.Build.cs`: adds `MeshDescription` and `StaticMeshDescription`.

Different from the brief:

- Leaves, grass and stalks cast no shadow. With leaf shadows the game ran at
  about 9.6 frames a second, without them about 10.8.
- The growing fruit is 0.57 m out and not 0.50, and at least 0.06 m across. At
  0.50 the leaves hid it.
- The leaf has 12 sides and not 8.

## Not done

- Nothing in the brief was skipped.

## Build

The build command in `AGENTS.md`: `Result: Succeeded` (`build-logs/0201.txt`).

## Tested

- `run-tests.ps1`: 228 run, 0 failed. Run before the last changes to the look,
  which do not touch the simulation.
- The game ran with `-SimShot` and closed by itself with exit code 0 and no errors.
- Pictures of a bush, fruit, a growing fruit and a toy, by day. The code that
  moved the camera for them is not in the commit.
- Frame rate on the second PC, with the AI model loaded on the same cards: about
  12.4 before this job, about 10.8 after.
- Not looked at: made food, old fruit, a half-eaten fruit, the bush on the tree
  house deck, and changing worlds during play.

## Combined with job 0126

On the branch `gserver/0201-plants-fruit-toys`, after merging
`job/0126-snaggle-danger`:

- `SimGameMode.cpp`: both jobs added an actor in the same place. Both are kept.
- `SimGrowthActor.cpp`: `Stone` is now `FootStone`. Unreal compiled it together
  with `SimCottageActor.cpp`, which has a `Stone` of its own.
- `AGENTS.md`: a new part, "Two PCs, one game".
- Build: `Result: Succeeded` (`build-logs/0201-combined.txt`).
- `run-tests.ps1`: 240 run, 0 failed.
- The game ran with `-SimShot`: exit code 0, no errors, 4 living and 2 eggs.
  About 11 frames a second.
- Not tested: the real wembit model with the bushes. The model is not in the
  repository, so this PC draws plain shapes. The Snaggle was not looked at.

## Questions

- A toy pushed against a cottage wall sticks through it. Toys can reach the edge
  of an area, and the wall stands on that edge. Not changed here.
