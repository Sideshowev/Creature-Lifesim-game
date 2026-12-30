# Report 0165: eating from its paws

## Done

- `SimWembitActor`, `SimWembitAnim`: after the first bite a wembit takes the food up, holds it between its paws before its mouth, and dips its head to it at each bite. Food that has shrunk is held closer. This starts at a drawn size of 0.65, so children do it and babies do not.
- `SimValleyActor`, `SimGrowthActor.cpp`, `SimGameMode.cpp`: food that is held is drawn there. It rises and falls as in 0162. If two eat the same thing, the first one holds it.
- `SimHud.cpp`: the notice said "A Snaggle took the egg of A wembit" when the mother had no name. It now says "A Snaggle took an egg".
- The simulation is unchanged.

## Not done

- With two at one fruit, the second still chews with raised paws and nothing in them.
- Food is still drawn from plain shapes. How it looks is GSERVER's part.

## Build

`final.ps1` (clean rebuild with the command in AGENTS.md): succeeded, 125 warnings, all C4251, as before. Output in `0165.txt`.

## Tested

- All 271 tests: passed. The 16 behaviour checks were not run again, because the simulation did not change.
- Filmed in the real game, staged:
  - A grown one, a child and a baby walk up to a fruit and eat it. They stop at the right distance and face it. The grown one and the child hold it from the side and from the front as they should. The baby's mouth meets the fruit on the ground.
  - Two grown wembits scold the Snaggle over an egg. After about three seconds it lays the egg down whole and goes away. They stayed 5 metres behind and out of the picture, so only the Snaggle's side of it was seen.
  - An egg hatches beside the sleeping Snaggle, and the young one walks off.
  - A wembit lifts an egg over its head and puts it down. The script made it do so.
  - The notice shows at the top right. This was before its text was changed; the new text was only built.
- Not tested: a bun held in the paws, two at one fruit, food snatched by the Snaggle out of a wembit's paws, the hand taking an egg back with the mouse.

## Questions

- May the wembit and Snaggle models go on the public GitHub repository? They are not in this commit.
