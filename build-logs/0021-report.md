# Report: sim/0021-doors

Built on `sim/0020-kit`. There is no brief for this job. It takes up a line
the scope doc marks as decided, in Step 10:

> Some of the deeper tools sit behind a door or switch that only a creature
> can work, so reaching them takes teaching.

`sim/0020-kit` built the switch. This builds the door. It also gives added
rooms a way in: the lore has them as sealed halls behind old gates.

## Done

**1. A gate shuts the join between two areas.** `FWorld::AddGate` puts one
in a join. While it is shut nothing is seen, smelled, reached or walked to
through it, and no wembit wanders toward it. It has a face on each side, so
a wembit on either side can work it.

**2. A wembit opens it by pushing it, and it stays open.** It keeps the
same three rules as the case: how many pushes, how close together, and
whether the caretaker's hand must be at it. The gate in the kit takes four
pushes in a row with the hand there.

**3. A sealed hall keeps the hand out too.** An area can be sealed.
`FWorld::MoveHand` refuses to go in until a gate into it has been opened.
Without this the hand could fly in and take what the gate was guarding.

**4. `SimWorldKit::AddHall`** adds an empty sealed hall to the test valley,
behind a gate in the north wall of the Terraces. `BuildTestValley` is
unchanged.

The world logs `GateOpened`. Gates and halls are saved with the world.

## Worth knowing

With the hand at the gate, a wembit looks at the hand and stops pushing.
The caretaker has to point at the gate. That is how the hand works
everywhere else too, but here the player will meet it.

## Checked

- 189 tests, 0 failed, on g++ -O2 with every warning as an error and no
  exceptions or RTTI, on clang -O2 the same, and on g++ with the address
  and undefined-behaviour sanitizers: identical results, no sanitizer
  reports.
- SimCheck, short run: 14 of 14 on g++ and on clang. Apart from the speed
  check's timing, every line is the same as on `sim/0020-kit`, as it should
  be with no gates in those valleys.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`. The full run of the checks was not
repeated on this branch.

## Questions

1. **The hand cannot enter a sealed hall.** The doc also says "the hand can
   travel and look anywhere". This is the one exception, and only until the
   gate is open. Should the camera be able to look inside before that?
2. **A gate stays open for good.** Should some shut again behind whoever
   goes through? A wembit could then be shut in.
3. **Words carry through a shut gate**, as they carry through walls.
