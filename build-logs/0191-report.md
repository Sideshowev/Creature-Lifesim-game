# Report 0191: picking up and putting down by hand

## Done

- `SimWembitActor.h/.cpp`: `TakesUpOrPutsDown`. It steps up to the thing, bends, and has its hands on it all the way up and
  all the way down. It stays turned to the thing until it lets go. Food that it takes from the ground to eat goes the same way.
- `SimWembitAnim.h/.cpp`: the thing can be on the ground, in the arms, or on the way. A deeper bend for low things.
- `SimValleyActor.h/.cpp`, `SimGrowthActor.cpp`, `SimEggActor.cpp`, `SimShownThing.h`: where each loose thing was drawn last,
  and a thing in the hands no longer flies or falls by itself.

## What was measured

Eight wembits, one after the other, each took its thing from the ground, held it and put it down: grown with fruit, bun, ball
and egg; child with fruit and ball; baby with fruit and ball. Both palms, in every frame. A frame fails above 0.5 cm.

| | largest gap, cm | frames failed |
|---|---|---|
| lifting | 1.0 | 0 to 2 % |
| holding | 0.04 | 0 % |
| lowering | 0.3 | 0 % |

The failed frames in the lift are single ones, at the moment the hands first touch. Before that, while they are still on their
way to the thing, there is a gap, as there should be.

## Not done

- Pushing, pulling and hitting still use fixed angles.
- With a thing right behind a tree or a wall it may step a few centimetres into that. Not looked into.
- The fingers do not close. The model has no bones in them.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0191.txt`.

## Tested

- All 281 tests: 0 failed. The behaviour checks were not run: nothing in the simulation changed.
- Six real moments from hour 30 of a game were filmed, found by the game itself. All were with fruit. In one of them a tree hid
  the wembit. They were filmed before the last change, which keeps it turned to the thing.

## Questions

- None.
