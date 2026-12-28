# Brief 0111: world settings

- **Status:** open
- **Branch:** `job/0111-world-settings`
- **Depends on:** brief 0110
- **Unreal version:** 5.9

## Goal

The World settings screen (scope doc, Step 10: Screens in the core game): "An
optional limit on creature numbers, and the controls". The simulation has the
limit and saves it with the world. The game has no way to set it, and only names
a few of its keys.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new
`SimSettingsPage.h` and `SimSettingsPage.cpp`; `SimPlayerController.h`,
`SimPlayerController.cpp`, `SimHud.cpp`. Also `build-logs/0111.txt` and
`build-logs/0111-report.md`.

## What to build

1. **O** opens and closes the page `World settings`.
2. Its first line is the limit: `Most wembits at once: no limit`, or a number.
   With that line marked, Right goes from no limit to 10, 20 and so on up to
   200, and Left goes back down to no limit. The next line says that eggs wait
   to hatch at the limit.
3. Below that, every control, one on a line. The keys of the tools are not
   listed, only that the kit names them, so that nothing is given away.
4. The line of keys at the bottom of the view names O.

## Do not

- No changing of keys. That can come with a real menu.
- No change to the simulation. A lower limit harms no living wembit.
- No UMG, Slate or assets.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] The page has been seen, the limit goes up and down and stops at both ends,
      and Left and Right do nothing on another line.
- [ ] With the limit reached, a due egg waits, and hatches when the limit goes.

## Notes for the reviewer

- The limit belongs to the world, not to the player: another world has its own.
- It can be changed while paused. It is a setting, not something done to the
  world.
