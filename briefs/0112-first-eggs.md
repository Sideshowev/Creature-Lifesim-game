# Brief 0112: choosing the first eggs

- **Status:** open
- **Branch:** `job/0112-first-eggs`
- **Depends on:** brief 0111
- **Unreal version:** 5.9

## Goal

"A new world starts by choosing starter genomes for the first eggs" (scope doc,
Step 10: Screens in the core game). The simulation has five starters. The game
gives every new world the same six eggs.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new `SimFirstEggs.h`
and `SimFirstEggs.cpp`; `SimValleyActor.h`, `SimValleyActor.cpp`,
`SimPlayerController.h`, `SimPlayerController.cpp`, `SimHud.cpp`. Also
`build-logs/0112.txt` and `build-logs/0112-report.md`.

## What to build

1. In the list of worlds, **0** opens the page `A new world: the first eggs` in
   place of the list. It has six lines, one for each egg: its number, its sex,
   its starter and what that starter is like.
2. Up and Down move the mark. Left and Right change the marked egg's starter,
   round and round. **Enter** starts the world, and **Escape** goes back to the
   list. F5 closes everything.
3. It opens each time on the six the game used before: Steady, Curious, Hearty,
   Gentle, Lively, Steady.
4. The world in play stays paused and unchanged until Enter. If it cannot be
   saved, no new world starts and the page stays.
5. After Enter nobody is chosen, the readings are forgotten and time runs.

## Do not

- No choosing of the number of eggs or of their sex: `LayFirstEggs` takes turns,
  so that any two next to each other are a pair.
- No change to the simulation. No UMG, Slate or assets.
- The very first world, made when there is none, keeps the six of point 3.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] The page has been seen, and a new world has the eggs that were chosen.
- [ ] Escape and F5 leave the world in play as it was.

## Notes for the reviewer

- What a starter is said to be like must match `SimGenome::MakeStarter`.
