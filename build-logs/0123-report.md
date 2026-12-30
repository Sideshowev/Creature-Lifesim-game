# Report 0123: the real wembit

## Done

- `SimWembitActor.h/.cpp` (new): one animated model for each wembit, as tall as
  its genes say. It plays the walk when it moves and the idle when it stands. A
  sleeping or dead one lies on its side with its eyes shut.
- `SimValleyActor.h/.cpp`: the ball and the cone are drawn only when nothing
  else draws the wembits.
- `SimGameMode.cpp`: puts the new actor in the world.

## Not done

- No picture and no model in the repository. The model is the developer's, and
  the repository is public.
- Moods on the face, fur colours, blending between movements, and a lighter
  model for far away. The brief leaves them out.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0123.txt`: 102 warnings, all C4251, as before.

## Tested

- Simulation tests: 228 run, 0 failed.
- A temporary script played the game by itself and took pictures. It is not in
  this commit. Six wembits were alive and six models were shown. Walking,
  standing and sleeping looked right in still pictures.
- 9.1 ms a frame on average over 8 seconds with six wembits, while another game
  was running on the same PC.
- Not tested: the walk in motion, a dead wembit, one carried by the hand,
  the ramp and the tree house, switching worlds, the game without the model, and
  more than six wembits.

## For you to try

- Watch a wembit walk. The walk was made for about 0.11 m a second, and wembits
  go much faster, so the legs play at up to three times their speed and the feet
  slide.

## Questions

- A packaged game includes only what it is told to. `Content/Wembit` is loaded by
  name, so it has to be added to the folders to always cook before the game is
  packaged.
