# Report: sim/0030-play-session

Built on `sim/0029-full-run`. There is no brief for this job. The scope doc's
Step 10 says what the player's mouse, keyboard and screens do. Until now the
world only had the acts themselves: scratch, slap, pick up, point, say.

## Done

`SimPlay.h` and `SimPlay.cpp`: one sitting at the game. The Unreal side only
has to say what is under the mouse, when the button goes down and up, and what
was typed. Everything else is here, where it can be tested without Unreal.

- **The mouse button on a wembit:** moving back and forth over it scratches,
  a quick press slaps, and a press held still does nothing.
- **The button on a loose thing or a tool:** it is carried until the button is
  let go. A tool goes into the kit.
- **The hand held still at a thing for half a second** points at it.
- **Pause** stops everything, and nothing can be done to the world while it
  lasts, naming included.
- **The creature list**, with name, life stage and place, then the eggs.
- **Notices** of big moments the player was not looking at. Picking one jumps
  to the creature or egg, or to where it happened.
- **Following** a creature until its body is gone.
- **Smooth movement:** the world moves 20 times a second, and the session
  gives the place in between for each frame drawn.
- **The first eggs of a new world**, one for each starter genome chosen. They
  take turns, female and male, and hatch 30 seconds apart.

## Checked

- 208 tests, 0 failed (8 new), on g++ -O2 with every warning as an error and
  no exceptions or RTTI, on clang++ -O2, and on g++ with the address and
  undefined behaviour sanitizers, with no sanitizer reports.
- SimCheck, short run, g++: 15 of 15, with the same lines as before. The
  world itself did not change.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`.

## My own picks, open to change

- The scope doc says "tap a creature sharply" and "rub a creature". The
  timing is mine: a quarter of a second for a tap, 40 centimetres for a rub.
- Pointing needs no button, because pressing on a toy picks it up, and a
  caretaker needs to point at toys to teach their names.

## Found on the way

The repo holds only the project's `Source` folder. There is no
`CreaturesLifeSimGame.uproject` and no `Config` folder in it, so a machine that
copies the repo cannot build the Unreal project. The rules in `AGENTS.md` point
at a project file on one PC.

## Question

Can the project file and the `Config` folder go into the repo too?
