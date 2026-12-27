# Brief 0103: the camera and the hand

- **Status:** open
- **Branch:** `job/0103-camera-and-hand`
- **Depends on:** brief 0102
- **Unreal version:** 5.9

## Goal

The player can fly about the valley and use the hand: scratch, slap, carry and
point. All the rules of the hand are already in `FPlaySession`. This job only
tells it where the mouse is and what the button does.

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`.

| File | New or existing | What goes in it |
|---|---|---|
| `SimPlayerController.h`, `SimPlayerController.cpp` | new | Mouse and keys |
| `SimCaretakerPawn.h`, `SimCaretakerPawn.cpp` | new | The camera |
| `SimValleyActor.h`, `SimValleyActor.cpp` | existing | Two more rows: the hand |
| `SimGameMode.cpp` | existing | Use the two new classes |
| `build-logs/0103.txt`, `build-logs/0103-report.md` | new | Build output and report |

## What to build

### `ASimCaretakerPawn : public APawn`

- A scene root and a `UCameraComponent` on it. No mesh and no collision.
- `void Fly(const FVector& Push, float DeltaSeconds)`: `Push` is forward, right
  and up, each -1 to 1. Move at 800 units a second along the camera's own
  forward and right, and the world's up. Keep the height between 100 and 4000
  units, and X and Y within 6000 units of the origin.
- `void Look(float TurnRight, float TurnUp)`: turn by degrees. Keep the pitch
  between -85 and 20.

### `ASimPlayerController : public APlayerController`

- `bShowMouseCursor` is true. Input mode is game and UI, not hiding the cursor
  while a button is held. `GetInputMouseDelta` can stay at zero while the
  cursor shows. If it does, work out the movement from `GetMousePosition` in
  this frame and the last one.
- Find the one `ASimValleyActor` with `TActorIterator` the first time it is
  needed, and keep it in a `TWeakObjectPtr`.
- Override `PlayerTick(float DeltaTime)`. After the parent's, in this order:
  1. Read keys with `IsInputKeyDown`: W, S, A, D, E for up, Q for down. Call
     `Fly`.
  2. If the right mouse button is down, call `Look` with the mouse movement
     from `GetInputMouseDelta`, times 2. Otherwise do steps 3 to 5.
  3. Get the ray under the mouse with `DeprojectMousePositionToWorld`. Find
     where it meets the plane Z = 35, which is the middle of a wembit. If it
     does not meet it in front of the camera, use `FPlayPointer()`. If it does,
     use `Session->PickAt(ASimValleyActor::ToSim(Point))`.
  4. Call `Session->MovePointer` with that.
  5. If `WasInputKeyJustPressed(EKeys::LeftMouseButton)`, call
     `Session->Press()`. If `WasInputKeyJustReleased`, call
     `Session->Release()`.
  6. If P was just pressed, turn `SetPaused` to the opposite of `IsPaused`.
  7. Read `Session->TakeDeed()`. If it is not `None`, write its name to the
     log, category `LogSimHand`.

The controller must tick before the valley actor in every frame. When the
controller finds the valley actor, call `Valley->AddTickPrerequisiteActor(this)`
once.

### The hand on screen

Two more rows in `ASimValleyActor`, drawn when `GetHand().bPresent`:

| Row | Mesh | Colour | Size | Height |
|---|---|---|---|---|
| Hand | Sphere | 1.0, 0.95, 0.80 | 0.35, 0.25, 0.15 | 0.90 |
| Hand pointing | Cone | 1.0, 0.95, 0.80 | 0.10, 0.10, 0.30 | 0.70 |

The cone shows only while the hand points at something, tip down.

## Do not

- Do not decide anything about scratching, slapping, carrying or pointing here.
  If the hand does the wrong thing, report it. The rules are tested elsewhere.
- Do not use Enhanced Input assets, and do not change `DefaultInput.ini`.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] The report says which of these a person tried, and what they saw. If
      nobody tried them, write "not tested by hand":
  - Rubbing over a wembit with the left button held writes `Scratched`.
  - A quick click on a wembit writes `Slapped`.
  - Pressing on a toy, moving, and letting go moves the toy.
  - Holding the mouse still over a plant shows the cone.
  - P stops every wembit, and P again starts them.

## Notes for the reviewer

- `PlayerTick` calls `MovePointer` every frame, also when the mouse lies still.
- Nothing in this job reads `FWorld` to decide what the hand may do.
