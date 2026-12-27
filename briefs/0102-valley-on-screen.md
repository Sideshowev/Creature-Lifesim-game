# Brief 0102: the valley on screen, in plain shapes

- **Status:** open
- **Branch:** `job/0102-valley-on-screen`
- **Depends on:** brief 0101
- **Unreal version:** 5.9

## Goal

The running simulation can be seen: the test valley's ground, its plants,
fruit, toys and beds, and wembits walking about, all as plain coloured shapes.
No art and no new assets. This is the first time anyone sees a wembit move.

## Files

All new files are in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`.

| File | New or existing | What goes in it |
|---|---|---|
| `SimValleyActor.h`, `SimValleyActor.cpp` | new | Owns the world and draws it |
| `SimGameMode.h`, `SimGameMode.cpp` | new | Starts a valley and a sun when play begins |
| `build-logs/0102.txt`, `build-logs/0102-report.md`, `build-logs/0102.png` | new | Build output, report, one screenshot |

## What to build

### `ASimValleyActor : public AActor`

```cpp
UCLASS()
class CREATURESLIFESIMGAME_API ASimValleyActor : public AActor
{
	GENERATED_BODY()

public:
	ASimValleyActor();
	virtual void Tick(float DeltaSeconds) override;

	// One metre in the simulation is 100 Unreal units. X stays X and Y stays Y.
	static FVector ToUnreal(FVec2 Place, double HeightMetres);
	static FVec2 ToSim(const FVector& Place);

	FWorld* GetSimWorld() const { return SimWorld.Get(); }
	FPlaySession* GetSession() const { return Session.Get(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void DrawGround();
	void DrawThings();

	// In this order, so the session is destroyed first.
	TUniquePtr<FWorld> SimWorld;
	TUniquePtr<FPlaySession> Session;

	// One for each row of the table below.
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Looks;
};
```

Include `SimPlay.h` and `SimWorldKit.h` in the header, after `CoreMinimal.h`.

**Constructor.** Turn ticking on. Make a scene root. For each row of this table
make one `UInstancedStaticMeshComponent`, attached to the root, with no
collision. Load the meshes with `ConstructorHelpers::FObjectFinder` from
`/Engine/BasicShapes/`. Each is 100 units across.

| Row | Mesh | Colour (linear) | Size in metres (X, Y, Z) | Height of centre |
|---|---|---|---|---|
| Ground | Cube | 0.16, 0.24, 0.10 | see `DrawGround` | -0.05 |
| Body | Sphere | 0.80, 0.70, 0.50 | 0.55, 0.45, 0.70 | 0.35 |
| Nose | Cone | 0.45, 0.25, 0.12 | 0.15, 0.15, 0.25 | 0.45 |
| Egg | Sphere | 0.90, 0.88, 0.80 | 0.30, 0.30, 0.40 | 0.20 |
| Food and Fruit | Sphere | 0.85, 0.20, 0.08 | 0.18, 0.18, 0.18 | 0.10 |
| Plant | Cylinder | 0.08, 0.35, 0.08 | 0.30, 0.30, 1.20 | 0.60 |
| Toy | Cube | 0.10, 0.30, 0.85 | 0.30, 0.30, 0.30 | 0.15 |
| Bed | Cylinder | 0.45, 0.32, 0.55 | 1.20, 1.20, 0.15 | 0.08 |
| Hazard | Cone | 0.90, 0.10, 0.10 | 0.60, 0.60, 0.60 | 0.30 |
| Anything else | Cube | 0.45, 0.50, 0.50 | 0.60, 0.60, 0.80 | 0.40 |

**BeginPlay.**

1. Make the world with seed 1, build the test valley in it with
   `SimWorldKit::BuildTestValley`, and add nine plants with
   `SimWorldKit::PlantMore`.
2. Lay six first eggs in the Cradle with `SimPlay::LayFirstEggs`, starters
   0, 1, 2, 3, 4, 0, centred on the Cradle's own centre.
3. Make the session.
4. For each row, make a `UMaterialInstanceDynamic` from
   `/Engine/BasicShapes/BasicShapeMaterial`, set its vector parameter `Color`,
   and set it on that row's component.
5. Call `DrawGround`.

**DrawGround.** One cube for each area: its centre and twice its `HalfSize`
from `FArea::Setup`, 0.1 metres thick. Make each 0.1 metres smaller on both
sides, so the edges between areas can be seen.

**Tick.**

1. Call `Session->Advance(DeltaSeconds)`.
2. Call `DrawThings`.
3. Every 10 seconds of real time write one log line, category `LogSimValley`:
   play time in hours with two decimals, how many are living, how many eggs.

**DrawThings.** Per-creature work in `Tick` is allowed in this job. For every
row but Ground: clear its instances, then add one for each thing.

- A creature is a Body at `GetCreaturePose`, and a Nose 0.3 metres in front of
  it, pointing the way it faces. `FPlaySpot::Facing` is in radians, and turns
  the same way as Unreal's yaw. Multiply every size by
  `Creature.GetGenes().Body.Size`. If it sleeps or is dead, halve the body's Z
  size and height.
- An object is drawn at `GetObjectPose`, in the row of its kind:
  `World.GetObjectType(Object.Type).Kind`. Skip it if `bRemoved` is true.

**EndPlay.** Reset the session, then the world.

### `ASimGameMode : public AGameModeBase`

- `DefaultPawnClass` is `ADefaultPawn`, which flies with the keyboard and mouse.
- In `BeginPlay`, after the parent's: spawn one `ASimValleyActor` at the
  origin, and one `ADirectionalLight`, movable, pitch -50, yaw 30, intensity 6.
  Spawn one `ASkyLight`, movable, with real time capture off and intensity 1.
- Put the player's pawn at (0, -1200, 900), looking at the origin.

### Running it

No map is saved. Use the engine's empty map with this game mode:

```powershell
& "<engine folder>\Binaries\Win64\UnrealEditor.exe" "<project file>" "/Engine/Maps/Entry?game=/Script/CreaturesLifeSimGame.SimGameMode" -game -windowed -ResX=1280 -ResY=720 -log
```

If the command line holds `-SimShot`, `ASimValleyActor` asks for one screenshot
after 150 seconds, with `FScreenshotRequest::RequestScreenshot`, and quits 2
seconds later with `FPlatformMisc::RequestExit(false)`. By then the
first four eggs have hatched. Unreal saves
the picture under `CreaturesLifeSimGame/Saved/Screenshots/`. Copy it to
`build-logs/0102.png`.

## Do not

- Do not create or change any asset, map or project setting.
- Do not add collision, physics, animation, sound or controls.
- Do not store anything about a creature in Unreal. Read it from the world each
  time.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] A run with `-SimShot` ends by itself and leaves a picture that shows the
      ground, plants, fruit and at least one creature.
- [ ] The log of that run has at least 14 `LogSimValley` lines, and the
      number living rises from 0 to 4.
- [ ] `run-tests.ps1` still passes.

## Notes for the reviewer

- Look at the picture first. If every shape is the same grey, the material
  parameter did not take.
- A creature should glide, not hop. If it hops, `GetCreaturePose` is not used.
