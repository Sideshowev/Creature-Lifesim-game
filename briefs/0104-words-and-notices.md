# Brief 0104: words, the wembit card and notices

- **Status:** open
- **Branch:** `job/0104-words-and-notices`
- **Depends on:** brief 0103
- **Unreal version:** 5.9

## Goal

The player can type words to the wembits and see what they say back, see who
is who, and hear of an egg, a hatching, a wembit in trouble or a death that they
were not watching. Plain text drawn on the screen. Real screens come later.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`.

| File | New or existing | What goes in it |
|---|---|---|
| `SimHud.h`, `SimHud.cpp` | new | Draws the text |
| `SimPlayerController.h`, `SimPlayerController.cpp` | existing | Typing, picking, following |
| `SimGameMode.cpp` | existing | `HUDClass` |
| `build-logs/0104.txt`, `build-logs/0104-report.md` | new | Build output and report |

## What to build

### Typing, in `ASimPlayerController`

- `FString TypedLine;` and `bool bTyping = false;`, both readable by the HUD.
- Enter while not typing starts typing. While typing, letters, space, backspace
  go to `TypedLine`, at most 40 characters, and no key moves the camera or
  pauses. Override `virtual bool InputKey(const FInputKeyEventArgs& Params)` for this
  and handle `IE_Pressed` and `IE_Repeat`. Return the parent's answer for
  every key that is not part of typing.
- Enter while typing calls `Session->Type` with the line in UTF-8, empties the
  line and stops typing. Escape empties it and stops typing.
- If the line begins with `name ` and a creature is chosen, call
  `Session->NameCreature` with the rest instead.

### Choosing and following

- `int ChosenId = SimWorld::NoCreature;`, readable by the HUD.
- The middle mouse button chooses the creature under the mouse, or none.
- Tab chooses the next living creature in `Session->ReadRoster`, going round.
  Skip eggs.
- F follows the chosen creature, or stops following if one is followed. While
  one is followed, each frame move the camera so that it stays 600 units
  behind and 400 above the creature's pose, and look at it. Any movement key
  stops following.
- N picks the oldest notice not yet seen, with `PickNotice`, and puts the
  camera 600 units from the spot, 400 up, looking at it.
- Once a frame call `Session->SetWatching` with the area and place the middle
  of the screen looks at, from `PickAt`, and a range of 12.

### `ASimHud : public AHUD`

Override `DrawHUD`. Use `DrawText` with `GEngine->GetMediumFont()`, white, with
a black copy one pixel down and right under it.

- **Above each speaker:** for every `GetUtteranceAt` of the world, its words
  joined with spaces, at `Project` of the speaker's pose, 130 units up. For the
  hand use the utterance's own `Position`. Skip it if it is behind the camera.
- **Bottom left:** `> ` and the line being typed, or `Enter: speak` when not.
- **Top left:** the chosen creature, one fact a line, from
  `SimInspect::ReadCaretakerCard`: name or "Unnamed", life stage, sex. Then its
  words, from `SimInspect::ReadWordsHeard`. Then whatever the card says the
  caretaker's tools show. Leave out what the card says is not known.
- **Top right:** the notices not yet seen, newest first, at most five. Words:
  "An egg was laid", "<Name or A wembit> hatched", "<Name or A wembit> is in
  trouble", "<Name or A wembit> died". Under them, `N: go there`.
- **Middle top:** `Paused` while paused.

## Do not

- Do not use UMG, Slate or any asset.
- Do not show anything the caretaker has no tool for. `ReadCaretakerCard`
  decides that. `ReadCard` must not be called.
- Do not show a score, a progress bar or a percentage for teaching.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] The report says which of these a person tried, and what they saw, or
      "not tested by hand":
  - Typing `toy` near a wembit shows `toy` above the hand.
  - Tab, then Enter, `name Bramble`, Enter: the card says Bramble.
  - Looking away until an egg hatches gives a notice, and N goes there.

## Notes for the reviewer

- Every word shown comes from the simulation. None is made up in the HUD.
- `ReadCard` does not appear in this job.
