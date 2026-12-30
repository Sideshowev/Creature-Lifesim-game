# Report 0167: indoor play

## Done

- `SimShownThing.h`, `SimGrowthActor.cpp`: a loose thing that is pushed glides to its new place in about half a second, and a ball turns as it rolls. It used to jump half a metre at once.
- `SimWorld.cpp`: a pushed or hit thing goes straight away from the body, and the body turns to it. It used to go wherever the body happened to face, sometimes back past the wembit. A pulled thing no longer ends up inside the body. A thing that a wall stops rolls off to the side with more room.
- `SimWorld.cpp`: in a game of tag, the thought of sleep ends the game only at tiredness 0.3 or more, and nobody falls asleep in the middle of one below that.
- `SimWorldTests.cpp`: one new test, for pushes in the open and in a corner.

## Not done

- A pushed fruit glides but does not turn.

## Build

`final.ps1` (clean rebuild with the command in AGENTS.md): succeeded, 125 warnings, all C4251, as before. Output in `0167.txt`.

## Tested

- All 273 tests: passed. 16 behaviour checks: passed.
- 36 valleys before and 36 after, 6 hours each, the same seeds. Per 3 valleys:
  - Games of tag: 538 before, 536 after. Full length: 304 before, 478 after. Ended by sleep: 194 before, 12 after.
  - Pushes that moved a toy: 2389 before, 3826 after.
  - Bites eaten and eggs laid: no clear change.
- With only the new direction, toys moved less often than before (1776). Rolling off a wall was added after that, on the guess that they got stuck there.
- Filmed in the real game, staged: tag between a grown one and a child in a cottage, in the tree house and on its deck; a ball pushed in both rooms.
- Not tested: a ball rolling off a wall was not seen on film (the one filmed stopped in a doorway); the new rule for sleep has no test of its own; a hit, a pull and a pushed fruit were not filmed.

## Questions

- May the wembit and Snaggle models go on the public GitHub repository? They are not in this commit.
