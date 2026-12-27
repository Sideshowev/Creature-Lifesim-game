# Brief 0105: the world is kept

- **Status:** open
- **Branch:** `job/0105-worlds-and-saving`
- **Depends on:** brief 0104
- **Unreal version:** 5.9

## Goal

The game keeps the player's worlds. It saves by itself every five minutes of
play and when it closes, and it opens again where the player left off. The
files and all the rules are in `FWorldShelf` (`SimShelf.h`). This job only calls
it.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`.

| File | New or existing | What goes in it |
|---|---|---|
| `SimValleyActor.h`, `SimValleyActor.cpp` | existing | Opening, saving, changing worlds |
| `SimPlayerController.cpp` | existing | The keys below |
| `SimHud.cpp` | existing | The list of worlds |
| `build-logs/0105.txt`, `build-logs/0105-report.md` | new | Build output and report |

## What to build

### In `ASimValleyActor`

```cpp
	bool OpenWorld(int Id);     // Saves the world in play, then opens this one.
	bool StartNewWorld();       // Saves the world in play, then starts a new one.
	bool SaveNow();             // False if the shelf could not write.
	int GetWorldId() const { return WorldId; }
	std::vector<FWorldCard> ReadWorlds() const { return Shelf->List(); }
	bool DidLastSaveFail() const { return bSaveFailed; }

private:
	TUniquePtr<FWorldShelf> Shelf;
	int WorldId = 0;
	bool bSaveFailed = false;
```

- **BeginPlay:** make the shelf on `FPaths::ProjectSavedDir()` made absolute,
  plus `Worlds`, in UTF-8. If the command line holds `-SimShot`, start a new
  world and never save. Otherwise open the last world of `List()` that is not
  broken, or start a new one if there is none.
- **StartNewWorld:** build the valley and lay the eggs as brief 0102 did in
  `BeginPlay`, but with a seed from `FMath::Rand32()`. Then `Shelf->Add` with an
  empty name, and keep the id.
- **OpenWorld:** load into a new `FWorld`. Only if that is `Ok`, destroy the
  session, then the old world, and put the new ones in their place. Otherwise
  leave the world in play as it is and return false.
- Both call `DrawGround` afterwards.
- **Tick:** after `Advance`, if `Session->IsSaveDue()`, call `SaveNow`.
- **SaveNow:** `Shelf->Save`. Call `Session->NoteSaved()` whatever the answer, so
  that a full disk does not make it try again in every frame.
- **EndPlay:** `SaveNow`, before the session is destroyed.

### Keys, in `ASimPlayerController`

F5 shows or hides the list of worlds. While it shows, the number keys 1 to 9
open the world on that line, and 0 starts a new world. The game is paused while
the list shows.

### In `ASimHud`

- The list, in the middle of the screen: number, name, hours played with one
  decimal, how many are living. A broken world says `cannot be read`. The last
  line is `0: a new world`.
- If `DidLastSaveFail`, at the bottom in the middle: `The world could not be
  saved. Is the disk full?`

## Do not

- Do not add a key or a menu that saves by hand, and none that goes back to an
  earlier save. The design has neither, on purpose.
- Do not delete a world. That needs a question to the player, and comes with the
  real screens.
- Do not write the files another way, and do not use Unreal's save game classes.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] Start the game, let it run two minutes, close it, and start it again: the
      `LogSimValley` lines of the second run go on from the hours of the first.
      Put both lines in the report.
- [ ] `CreaturesLifeSimGame/Saved/Worlds/` holds `world-1.world`, and Git does not
      list it.

## Notes for the reviewer

- `SaveNow` must run before the session and the world are destroyed.
- `OpenWorld` on a broken world leaves the player where they were.
