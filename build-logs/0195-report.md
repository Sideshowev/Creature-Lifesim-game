# Report 0195: hands that belong to their arms

The developer saw it on the pictures of 0190 to 0194: the hands look as if they are not attached to
the arms, and they twist in unnatural ways. They were right. Only the gap between the palm and the
thing had been measured, so a broken wrist passed.

## What was wrong

- The elbow of the model sat two thirds down the arm, almost at the wrist. What moved as a forearm was
  a band of 2 cm.
- The hand turned about the middle of its palm, so when it bent it came out of the side of the sleeve.
- The hand took any angle that the thing asked for, and the forearm took none of the twist.

## Done

- `SK_Wembit.uasset`: elbows moved up by 1.5 cm to the middle of the arm, wrists up by 1.1 and 1.4 cm
  to where the arm is thinnest. The skin and the fur of the arms share their bones smoothly at both.
  No corner of the model moved at rest. The two lighter versions for far away were made again from it.
- `SimWembitAnim.cpp`:
  - The animations keep their turns, and the elbow and the wrist their new places.
  - When a hand holds something, the elbow swings and the hand turns on the thing until the wrist and
    the arm are at ease. The whole arm shares the twist. A wrist bends 55 degrees at most. What is
    left the hand gives, with its palm still on the thing.
  - Knuckles spread for a finger that would be inside the thing.
  - Scolding and waving lift the forearm from the elbow.

## Tested

- The skin at rest: every corner moved by 0.0 cm. Weights read back within 0.0001.
- Holding and eating, ten wembits, 763 to 3444 frames each: palms on the thing in all frames but those
  in which a child begins to eat (3.3 %, up to 1.0 cm). Wrists bend 38 to 50 degrees, 54 at most, and
  twist 0. The most a wrist changes from one frame to the next is 4.4 degrees.
- Fingers are within 0.5 cm, but for two on the left hand of a grown one with a ball or an egg: they
  sink in by 0.5 to 0.7 cm.
- Pushing, pulling and hitting balls and fruit: 0 % of frames off by over 0.5 cm, 0.25 cm at most.
  Another wembit pulled 0 %, pushed 23 %, hit all frames (0.6 to 1.2 cm). A plant fails as before.
- All 22 actions were filmed and looked at close up.

## Not done

- Pushing plants, and blows that land on the fur of another.
- Rubbing the belly, the hurt side, the ear and hugs are not yet laid on the body by the palms.
- Speed with many wembits holding things at once was not measured.

## The checks

The film for pushing now loads each moment that it looks for, because the live game drifted away from
the moments found on a copy.

## Build

The clean rebuild (`build-logs/0195.txt`) passed, with the 125 warnings of before (all C4251). All 281
tests pass. The model files hold no user name and no folder. The simulation is unchanged, so the
behaviour checks were not run again. The lighter versions for far away have not been filmed.

## Questions

None.
