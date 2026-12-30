# Report 0172: sleepy, hurt and scared show from afar

## Done

- `SimWembitAnim.h`, `SimWembitAnim.cpp`: three new movements. Sleepy nods off and jerks up, about every four seconds.
  Hurt bends over to its left side and holds it. Scared ducks, trembles, lays its ears flat and looks about.
- `SimWembitActor.cpp`: they show while a wembit stands or sits with nothing else to do. A sleepy or hurt one no longer
  washes, scratches, sniffs or stretches meanwhile. That had hidden the nodding for a good part of the time.

## Not done

- The Snaggle's moods. That is the next job.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths: succeeded, 125 warnings, all C4251. The output is in `build-logs/0172.txt`.

## Tested

- All 274 tests: 0 failed.
- Filmed with the body chemistry set by the script: eight moods side by side, grown and with the same fur, from the
  follow camera's distance (compared with the film of 0171) and closer.
- Left over from 0171: a child shows hungry and bored as a grown one does. A hungry wembit that walks off, with the
  world running and the script moving it, drops the pose at once.
- Judged from still pictures, by the one who made it. The trembling is too fast to judge that way.
- Not tested: children that are sleepy, hurt or scared; a scared wembit that stops between two runs in ordinary play.
- The 16 behaviour checks were not run, because the simulation is the same as in 0168.

## Questions

- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
