# Report 0192: pushing, pulling and hitting by hand

## Done

- `SimWorld.cpp`: a wembit goes right up to a toy, a machine, a lever, a gadget or another wembit before it pushes, pulls or hits it.
- `SimWembitActor.h/.cpp`: `WorksAt`. It steps up, has its palms on the thing after a fifth of a second, and sends it off, draws
  it in, leans on it or strikes it.
- `SimWembitAnim.h/.cpp`: hands on a flat side, on the near side of a round thing, and the right hand alone.
- `SimValleyActor.h/.cpp`: the shape of what stands where it is, and which things are pushed over the ground.
- `SimGrowthActor.cpp`, `SimEggActor.cpp`: such a thing rolls and does not fly.

## What was measured

Real moments, found by the game itself from hour 27 on, one of each kind. The gap between palm and surface in every frame that the
hands should be on it. A frame fails above 0.5 cm. The moments before and after are not the same ones.

| | before, cm | after, cm | failed after |
|---|---|---|---|
| ball: pushed, pulled, hit; grown, child and baby | 29 to 71 | 0 to 0.2 | 0 % |
| fruit: pushed, pulled, hit | 40 (push) | 0 to 0.3 | 0 % |
| machine: pushed, pulled, hit | not measured | 0 to 0.1 | 0 % |
| another wembit: pushed, pulled | 23 to 73 | 0.1 to 2.1 | 4 to 8 % |
| another wembit: hit | 22 to 63 | 0 to 0.8 | 50 to 67 % |

On another wembit the gap is to the nearest point of its skinned model, which moves and is not evenly round. The hand is on or in the
fur, up to 0.8 cm off in a blow.

The first version also went nearer to food that it only pushed about. With that, 58 % of the pupils in the check "A word" passed over
64 runs, against 69 % before. So food was left out. Now that check gives the very same results as before in 48 of 48 runs.

12 games of 60 hours before and 12 after: 13.8 and 14.1 births, no deaths, asleep 36.5 % and 35.8 % of their lives.

## Not done

- Plants: a wembit that pushes one still uses fixed angles.
- A gate and a lever were not seen in the filmed games. They use the same code as the machine.
- In the filmed blows on another wembit the fur is not hit exactly in every frame, see above.
- The fingers do not close. The model has no bones in them.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. Succeeded, 125 warnings, all C4251. The output is in
  `build-logs/0192.txt`.

## Tested

- All 281 tests: 0 failed. All 16 behaviour checks: 0 failed.
- Picking up, holding and putting down were measured again, before the last change to the world: holding and lowering 0 % failed, one
  frame of a lift 0.9 cm.

## Questions

- None.
