# Report 0189: the wembit and Snaggle models

## Done

- `CreaturesLifeSimGame/Content/Wembit` and `CreaturesLifeSimGame/Content/Snaggle`: the 3D models, their textures, materials
  and animations, as the game uses them. The developer asked for this.
- The importer had written the folders of the source files into 21 of the 34 files, and the Windows user name into seven of
  those. Each path was replaced with neutral text of the same length. Nothing else in the files changed.

## Tested

- All 34 files were searched after that, for plain and for two-byte text: no user name, no folder of this PC.
- The game was played with the cleaned files, and both creatures were filmed. No error about them in the log.

## Not done

- To import a model again, its source file has to be picked by hand, because the old path is gone.
