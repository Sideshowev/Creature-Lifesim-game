# Report: sim/0036-worlds

Built on `sim/0035-unreal-jobs`. No brief. The design says a player keeps several
worlds, each with one save that only moves forward, and that the game saves by
itself. Until now a world could be turned into bytes, and nothing kept them.

## Done

- **`FWorldShelf`** (`SimShelf.h`): the player's worlds in one folder, one file
  each. It lists them with name, hours played and how many are living, without
  loading any. It adds, saves, loads, renames and removes a world.
- **A save never goes back.** The shelf refuses to save an earlier moment over a
  later one.
- **A crash costs no world.** A save is written beside the old one and then
  takes its place. The one before stays until the next save, and is read only
  if the newest is broken.
- A save made by a later version of the game is left alone and named as such.
- **Saving by itself:** `FPlaySession::IsSaveDue` after every five minutes of
  play. Paused time does not count.
- A world saved while the hand held something comes back with the thing put down.
- `FWorld::SetMaxCreatures`, for the limit in the world settings.
- **Brief 0105** has the Unreal side use all this.

## Checked

- 221 tests, 0 failed (10 new), on g++ -O2 with every warning as an error and
  no exceptions or RTTI, on clang++ -O2, and on g++ with the address and undefined
  behaviour sanitizers, with no sanitizer reports. They pass against the core
  as a library of its own too.
- The program was killed 1,000 times while it saved without a break. 635 times
  that left a half-made file behind. The world loaded every time and never went
  back.
- SimCheck, short run, g++: 16 of 16, with the same lines as before.
- Not checked: a power cut, which can lose what the system had not written to
  the disk yet. The save before it is there for that. Nor a full disk, the
  Windows compiler and the Unreal build.

## Question

A player can still copy the files by hand and go back that way. The game does
not try to stop it. Is that all right?
