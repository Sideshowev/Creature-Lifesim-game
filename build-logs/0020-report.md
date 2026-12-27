# Report: sim/0020-kit

Built on `sim/0019-pangs`. There is no brief for this job. It takes up the
caretaker's tools from Step 10 of the scope doc:

> The caretaker starts with the bare hand: scratch, slap, point, carry,
> speak and call. Every other tool is something the older race left behind,
> waiting somewhere in the world. A tool is found by picking it up. It then
> stays in the caretaker's kit for that world. A tool lets the caretaker see
> more or care better. No tool lets the caretaker control a creature.

and two lines beside it: the creature card shows "the words the player has
heard it say", and "some of the deeper tools sit behind a door or switch
that only a creature can work, so reaching them takes teaching".

## Done

**1. Tools and the kit.** `ETool` names the doc's seven: health scanner,
drive scanner, word log, family log, beacon, chem scanner, brain scanner.
An object type can be a tool. When the hand picks one up, the tool leaves
the world and joins the kit. `FWorld::HasTool`, `GiveTool`, `CountTools`.
The kit is part of the hand, so it is saved with the world.

**2. What each tool shows.** `SimInspect::ReadCaretakerCard` is the
caretaker's view of a creature.

| The caretaker has | The card shows |
|---|---|
| the bare hand | name, life stage, sex, where it is, how many words the caretaker has heard it say |
| health scanner | health and age |
| drive scanner | its six drives |
| family log | parents and number of children |
| word log | how many words it knows, and the word list through `ReadCaretakerWords` |
| brain scanner | its last decision, through `ReadCaretakerDecision` |
| chem scanner | any chemical, through `ReadCaretakerChemical` |

The full readings from `sim/0013-notices` are unchanged, for a developer
mode.

**3. The words the caretaker has heard.** What a creature says within 12
metres of the hand counts as heard, and the word is marked.
`SimInspect::ReadWordsHeard` lists them. It needs no tool.

**4. The beacon.** `FWorld::SoundBeacon` reaches every waking creature
within 40 metres, through walls, where typed words reach 8. To a creature
it is a word, and it is learned like one: sounded while the creature is
looking at the hand, it comes to mean the hand. A creature that knows it
then knows where the hand is for up to fifteen seconds after each sound,
and turns to it. In the test, a wembit given twelve lessons came to the
hand from 25 metres away with its back turned. Its untaught twin did not
come within 12 metres.

**5. The case.** The brain scanner lies inside a case with a lever. The
case opens only with the caretaker's hand at it and a creature pushing the
lever four times in a row. Neither can open it alone.

**6. Where the tools lie.** `SimWorldKit::AddToolTypes` and `PlaceTools` put
them in the test valley, the plainest nearest the nursery: the health and
drive scanners in the Cradle, the word log and family log on the Terraces,
the beacon in the Works, the chem scanner in the Tangle, and the case at
the Tangle's far end. `BuildTestValley` itself is unchanged, so no earlier
test or check has tools in it.

## What was tried first, and why it changed

Six wembits left alone for forty hours in the valley with the tools, four
valleys:

- **They carried the tools off**, up to 48 metres from where they lay. So
  a creature can no longer pick up or shove a tool. The hand still can.
- **They opened the case by accident**, in every valley within ten hours,
  when one push was enough.
- A stiff lever did not stop that, even with each push that opens nothing
  made a small disappointment. With four pushes in a row needed, three
  valleys of four opened it. With eight, 5 cases of 12 were opened in six
  valleys, and with twelve, 3 of 12. A wembit that falls into the habit of
  pushing a thing keeps at it.
- So the case takes two: it works only while the hand is at it. A wembit
  alone can push all day and get nothing. The caretaker has to bring a
  wembit to the case and get it to push.

## Checked

- 187 tests, 0 failed, on g++ -O2 with every warning as an error and no
  exceptions or RTTI, on clang -O2 the same, and on g++ with the address
  and undefined-behaviour sanitizers: identical results, no sanitizer
  reports.
- SimCheck, short run: 14 of 14 on g++ and on clang, and every line the
  same as on `sim/0019-pangs`, as it should be with no tools in those
  valleys.

Not checked anywhere: the Windows compiler, the Unreal build,
`run-tests.ps1`, `run-checks.ps1`. The full run of the checks was not
repeated on this branch.

## Questions

1. **The case needs the caretaker's hand as well as a wembit.** The doc
   says a door or switch "that only a creature can work". This is a little
   more than that. Without it, wembits opened the case by themselves. Is
   the two-together rule right, or should an untaught wembit sometimes
   stumble on a tool?
2. **Wembits cannot move tools.** Should they be able to? A tool carried
   off by a wembit would have to be found again.
3. **The beacon shows where the hand is only to a wembit that has learned
   it.** An untaught wembit hears a strange noise from nowhere. The other
   way, every wembit would turn to it from the first time.
4. **The beacon is the word "beacon" to a wembit.** If the caretaker types
   that word, a wembit hears the same thing, only from 8 metres and without
   learning where the hand is.
5. **Hearing takes the hand, not the camera.** The caretaker has heard
   what was said within 12 metres of the hand. The game may prefer what was
   said in view of the camera.
6. **Doors.** No door or switch that lets a wembit into a closed area is
   built yet. Only the case.
