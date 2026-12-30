# Report 0159: no tag on the ramp

## Done

- Joined `fix/sleep-and-punishment-check` (a hurt, tired wembit no longer falls asleep and
  wakes at every other step, and the Punishment check gathers enough readings).
- `SimWorld.cpp` (`BeginPlay`): a game of tag does not begin where one side is shorter than
  three metres. The ramp is two and a half metres wide.
- `SimBreedingTests.cpp`: a test with the same two children in a wide place, where they play,
  and in one as wide as the ramp, where they do not.

## Not done

- Wembits stand still for about half of their waking time. I tried a change for one part of
  it and took it out again. Wembits that are ready to mate stood beside others that could
  not be their mate for 5% of all waking time. With a rule that they look elsewhere it was
  2%, but they then stood beside fruit and toys instead, and stood still 51% of the time in
  place of 46%. Eggs were the same, 60 in 12 valleys. After laying, a female rests for up
  to ten hours, so most who are ready are males with no mate to find.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0159.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 263 run, 0 failed.
- Behaviour checks: 16 run, 0 failed. Punishment passes again, with the joined fix.
- 12 crowded valleys of three hours, before and after: games of tag 3972 and 3938, wembit
  steps in a game on the ramp 22,720 and 0. Turning to and fro for six steps or more on the ramp
  happened 5 times and once, and anywhere else 149 and 129 times. The longest was 14 steps
  (0.7 seconds) both before and after, and not on account of tag.
- The case of 28 steps that the review names (seed 4008, wembit 12) was not replayed by itself.
- Not filmed.

## Questions

- Should males who find no mate for hours lose the urge for a while, so that they do other
  things? That changes how breeding works, so it was left alone.
