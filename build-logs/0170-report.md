# Report 0170: the Snaggle turns round before it walks off

## Done

- `SimSnaggleActor.h`, `SimSnaggleActor.cpp`: a calm Snaggle turns round first, head before body, and then walks. In one
  real turn of the test world it slid about 45 cm backwards before. Now it stays where it is, and catches up after.
- `SimValleyActor.h`, `SimValleyActor.cpp`: what it has in its mouth goes along with the drawn Snaggle.
- `SimWembitActor.cpp`: a wembit that is drawn a little behind on a ramp gets the height of the ramp there.

## Not done

- The feet on the ramp. Measured in a walk up and down, the foot bones are 0 to 4 cm above the slope, and 0 to 3 cm
  above the ground on level ground. That leaves nothing worth changing.

## Build

- Clean rebuild with the command in `AGENTS.md`, this PC's paths. The output is in `build-logs/0170.txt`.

## Tested

- All 274 tests: 0 failed.
- Filmed: one real turn of the Snaggle, before and after. Staged with the world paused: the Snaggle turning half round
  and a quarter round, the quarter turn also with a fruit in its mouth; a wembit turning round with a ball, with a
  fruit, and on the ramp. What is carried swings round with the body.
- The 16 behaviour checks were not run, because the simulation is the same as in 0168.
- Not tested: an egg in its mouth (the film had none, a fruit goes the same way), a turn right beside a wall or on the
  deck. There the drawn one waits where it stood a moment ago, so it should not go into a wall, but that was not filmed.

## Questions

- May the wembit and Snaggle models go on the public GitHub page? They are not in this commit.
