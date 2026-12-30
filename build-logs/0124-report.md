# Report 0124: a better walk, and moods

## Done

- `SimWembitAnim.h/.cpp` (new): blends the stand, the stand before it and the
  walk, with longer steps. The eyelids and the face shapes come from the mood, also
  during a walk.
- `SimWembitActor.h/.cpp`: picks the mood from the wembit's drives and from the
  last scratch or slap, lays it down gently, and lets a sleeper breathe.
- `SimHud.cpp`: `MostRosterLines` is now `MostListedLines`. The brief does not list
  this file. `SimPlayerController.cpp` has a constant with the same name, and with
  the new files Unreal compiled the two together, so the first full rebuild failed.

## Not done

- The model's "curious" animation is not used yet.
- The model's own walk is still slower than a wembit. The legs now need up to about
  four times their speed and get at most 3.5, so the feet slide a little.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0124.txt`: 102 warnings, all C4251, as before.

## Tested

- Simulation tests: 228 run, 0 failed.
- After the last change, a rename in `SimHud.cpp`, the game was built and not played
  again.
- A test script, not in this commit, played the game and took pictures. The walk
  was seen from the side and from the front. Each of the seven moods was set by hand
  on a wembit with the world paused, and each could be told from the others.
- Without setting anything, six wembits were looked at every 10 seconds over a
  little more than a game day. With a limit of 0.5, 89 looks in 100 were calm. The
  limit is now 0.4. This was not counted again.
- 11.2 ms a frame with six wembits, while another game was running.
- Not tested: the movement in motion, since only pictures were seen; a real scratch
  or slap with the mouse; a dead wembit; more than six.

## Questions

- None. A wembit that plays with a toy stands partly inside it. That was so with
  the plain shapes too, and is left for another job.
