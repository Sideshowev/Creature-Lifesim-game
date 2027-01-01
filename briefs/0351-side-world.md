# 0351: The side-view world, in gray

The game moves to a side view. This job builds the world for it in the
simulation, without any art, and measures how wembits live in it.

## Do

1. `SimSideWorld` in the simulation core builds a world of three levels:
   treetops, ground and below ground. Nine places, each with something the
   others lack: the Cradle, the Green, the Terraces, Reedwater, the Tangle, the
   Treetops, the Works, the Glow caves and the Snaggle's den.
2. Brains, senses and walking stay as they are. Each level is a strip of its
   own on the flat map, and stairs are strips between them. Only the picture
   folds them above each other, from the height of their floors.
3. Tests: every place can be reached, no two overlap, no floor has a step, each
   level has its height, and wembits climb up, down and come home.
4. Measure it beside the open valley: who starves, which places are visited.

Files: `SimSideWorld.h`, `SimSideWorld.cpp`, `SimSideWorldTests.cpp`.

## Not in this job

Gates that open the world bit by bit, the raft, lifts, healing plants, art and
anything in Unreal. The open valley stays the world of the game.

## Done when

All tests pass, and the report has the numbers of point 4.
