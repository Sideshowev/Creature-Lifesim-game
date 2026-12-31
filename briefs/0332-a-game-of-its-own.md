# 0332: a game of its own

So far the game was only run from the editor's program. Built as a game of its own it would start in the demo room of
Unreal's template, and it would have no wembits and no Snaggle: they are loaded by name, and Unreal leaves out what it
does not see in use.

This brief names these project settings:

- `Config/DefaultGame.ini`: `DirectoriesToAlwaysCook` for `/Game/Wembit`, `/Game/Snaggle` and `/Game/World`.
- `Config/DefaultEngine.ini`: `GameDefaultMap` is `/Engine/Maps/Entry`, and `LocalMapOptions` names `SimGameMode`. What
  the editor opens at its start stays the same, and so does the game mode for Play in the editor.

- `SimEggActor.cpp`: one line used a constructor that only the editor has. The code must build for the game too.
- `SimEggActor.cpp`, `SimGrowthActor.cpp`: the meshes made in code say how dense their texture is. Only the editor
  works that out by itself, and without it the game reports an error.

Done when: a Development build made with `RunUAT BuildCookRun` starts by itself in the valley and shows the new
wembits with their fur and the Snaggle, and its log names no missing file. The build itself is not committed.
