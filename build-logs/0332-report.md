# Job 0332: a game of its own

## Done

- `Config/DefaultGame.ini`: `/Game/Wembit`, `/Game/Snaggle` and `/Game/World` are always packed.
- `Config/DefaultEngine.ini`: the game starts on `/Engine/Maps/Entry` with `SimGameMode`. The map the editor opens and
  the game mode for Play in the editor are as before.
- `SimEggActor.cpp`: a line used a constructor that only the editor has, so the game did not build without the editor.
- `SimEggActor.cpp`, `SimGrowthActor.cpp`: the egg and leaf meshes made in code say how dense their texture is.
  Without it the game reported an error in its second frame. `SimGrowthActor.cpp` is one line in the plants' code.

## Not done

- No Shipping build, no installer, no icon and no name. The project is still called "First Person BP Game Template" in
  its settings.
- The new wembits still need `-NewWembits`. Without it the game shows the old look.
- Unused parts of Unreal's template were not looked at. The build is 1.2 GB, with 368 MB for the program itself.

## Build

- `RunUAT BuildCookRun`, Development, Win64: passed, the last time from the final code. 0 errors and 3 warnings when
  packing. They are about import notes (`UsdAssetUserData`) in the two fur files. The fur is drawn all the same.
- A full rebuild for the editor passed (`-DisableAdaptiveUnity`), 125 warnings, all C4251. Output in `0332.txt`.

## Tested

- 287 tests, 0 failed.
- The standalone game, started with no map or mode named: it opens in the valley with six eggs. Its log has no errors.
- The same game with a test script in it, 152 pictures: the new wembits of both coats with fur and faces, and the
  Snaggle growling and carrying an egg. No material was missing. The script is taken out again.
- Not tested: saving and loading a world in the standalone game, its speed, and another PC.

## Questions

- What should the game be called in its window and files?
