# Brief 0201: fruit bushes, fruit and toys that look like themselves

- **Status:** open
- **Branch:** `job/0201-plants-fruit-toys`
- **Depends on:** brief 0122
- **Unreal version:** 5.9

Jobs made on the second PC are numbered from 0201, so that the two PCs never use
the same number.

## Goal

Plants are green posts, fruit are red balls and toys are blue cubes. After this
job a plant is a round leafy bush on a short trunk with stones and grass at its
foot, a fruit is orange with a stalk and a leaf, made food is a small bun, and a
toy is a painted ball. The player can see a bush's next fruit swell on it.

## Files

Only these files may be created or changed.

| File | New or existing | What goes in it |
|---|---|---|
| `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimGrowthActor.h` | new | the class below |
| `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimGrowthActor.cpp` | new | its code |
| `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimValleyActor.cpp` | existing | one `if` in `DrawThings` |
| `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimGameMode.cpp` | existing | spawn the new actor |
| `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/CreaturesLifeSimGame.Build.cs` | existing | two modules |
| `build-logs/0201.txt`, `build-logs/0201-report.md` | new | build output and report |

## What to build

Follow the style of `SimTreeHouseActor.h/.cpp`, which solves a similar problem.

### 1. Build.cs

Add `"MeshDescription"` and `"StaticMeshDescription"` to
`PrivateDependencyModuleNames`.

### 2. `ASimGrowthActor`

```cpp
// Draws the fruit bushes, the fruit, the made food and the toys.
UCLASS()
class CREATURESLIFESIMGAME_API ASimGrowthActor : public AActor
{
	GENERATED_BODY()
public:
	ASimGrowthActor();
	virtual void Tick(float DeltaSeconds) override;
	void SetValley(ASimValleyActor* InValley) { Valley = InValley; }
protected:
	virtual void BeginPlay() override;
private:
	void BuildPlants(const FWorld& World);   // Once for each world shown.
	void DrawLoose(const FWorld& World);     // Every frame.

	UPROPERTY() TObjectPtr<ASimValleyActor> Valley;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Parts;  // One for each row of the part table.
	UPROPERTY() TObjectPtr<UStaticMesh> LeafMesh;
	int BuiltFor = 0;   // The valley's count of worlds shown when the plants were built.
};
```

Tick in `TG_PostUpdateWork`. Make the components in the constructor, as
`ASimValleyActor` does: movable, no collision, material
`/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial`. In `BeginPlay` make
`LeafMesh`, give it to the three leaf parts and the fruit leaf part, then give
each part a dynamic material instance and set its `Color`.

The part table, in this order. Sphere, cone and cylinder are the engine's basic
shapes, which are 1 m across at scale 1.

| Part | Shape | Colour (linear) | Drawn |
|---|---|---|---|
| Trunk | Cylinder | 0.13, 0.065, 0.035 | once |
| Core | Sphere | 0.035, 0.075, 0.03 | once |
| LeafLow | leaf | 0.04, 0.10, 0.045 | once |
| LeafMid | leaf | 0.10, 0.19, 0.05 | once |
| LeafHigh | leaf | 0.23, 0.31, 0.08 | once |
| Stone | Sphere | 0.16, 0.16, 0.17 | once |
| Grass | Cone | 0.17, 0.26, 0.06 | once |
| Fruit | Sphere | 0.78, 0.17, 0.035 | every frame |
| OldFruit | Sphere | 0.25, 0.10, 0.04 | every frame |
| Stalk | Cylinder | 0.10, 0.05, 0.025 | every frame |
| FruitLeaf | leaf | 0.10, 0.19, 0.05 | every frame |
| Bun | Sphere | 0.55, 0.28, 0.09 | every frame |
| BunTop | Sphere | 0.80, 0.62, 0.38 | every frame |
| Ball | Sphere | 0.80, 0.70, 0.50 | every frame |
| Band | Cylinder | 0.04, 0.36, 0.38 | every frame |

### 3. The leaf mesh

A shallow round dome 1 m across, seen from both sides, made in code. Use this
function. If a name in it is wrong for 5.9, look it up in the engine headers.

```cpp
UStaticMesh* MakeLeafMesh(UObject* Outer, UMaterialInterface* Material)
{
	FMeshDescription Description;
	FStaticMeshAttributes Attributes(Description);
	Attributes.Register();
	TVertexAttributesRef<FVector3f> Places = Attributes.GetVertexPositions();
	TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
	const FPolygonGroupID Group = Description.CreatePolygonGroup();
	Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Leaf");

	constexpr int Sides = 8;
	const FVertexID Middle = Description.CreateVertex();
	Places[Middle] = FVector3f(0.0f, 0.0f, 12.0f);
	FVertexID Rim[Sides];
	for (int Side = 0; Side < Sides; ++Side)
	{
		const float Turn = UE_TWO_PI * Side / Sides;
		Rim[Side] = Description.CreateVertex();
		Places[Rim[Side]] = FVector3f(50.0f * FMath::Cos(Turn), 50.0f * FMath::Sin(Turn), 0.0f);
	}
	const auto AddFace = [&](FVertexID A, FVertexID B, FVertexID C, float Up)
	{
		FVertexInstanceID Corners[3];
		const FVertexID Points[3] = { A, B, C };
		for (int Corner = 0; Corner < 3; ++Corner)
		{
			Corners[Corner] = Description.CreateVertexInstance(Points[Corner]);
			const FVector3f Place = Places[Points[Corner]];
			Normals[Corners[Corner]] = FVector3f(Place.X * 0.01f, Place.Y * 0.01f, 1.0f).GetSafeNormal() * Up;
		}
		Description.CreateTriangle(Group, Corners);
	};
	for (int Side = 0; Side < Sides; ++Side)
	{
		const FVertexID Here = Rim[Side];
		const FVertexID Next = Rim[(Side + 1) % Sides];
		AddFace(Middle, Next, Here, 1.0f);    // From above.
		AddFace(Middle, Here, Next, -1.0f);   // From below.
	}

	UStaticMesh* Mesh = NewObject<UStaticMesh>(Outer);
	Mesh->GetStaticMaterials().Add(FStaticMaterial(Material, TEXT("Leaf")));
	UStaticMesh::FBuildMeshDescriptionsParams Params;
	Params.bFastBuild = true;
	Params.bMarkPackageDirty = false;
	Params.bCommitMeshDescription = false;
	Mesh->BuildFromMeshDescriptions({ &Description }, Params);
	return Mesh;
}
```

### 4. A bush, for every object whose type has kind `EObjectKind::Plant`

Metres, measured from the plant's place on its floor
(`ASimValleyActor::ToUnrealOnFloor`). Take all chance from one
`FRandomStream Chance(Object.Id)` for each plant, so a bush looks the same every
time. Multiply every length by one size for the plant, `Chance.FRandRange(0.9, 1.1)`,
and turn the whole bush by a chance yaw.

- Trunk: 0.16 across, from the ground up to 0.5.
- Core: an ellipsoid with its middle at height 0.80, 0.94 across and 0.74 high.
- Leaves: 300, spread evenly over an ellipsoid with the same middle and
  half-sizes 0.55, 0.55, 0.45, by the golden-angle spiral. For leaf `i`:
  `Z = 1 - 2 * (i + 0.5) / 300`, `Turn = i * 2.39996`. Move each one in or out:
  multiply its distance from the middle by
  `0.96 + 0.07 * sin(5 * Turn2) * cos(4 * Z)`, where `Turn2` is its real angle
  round the bush, so the crown is lumpy. A leaf is 0.13 to 0.19 across and its
  up direction points away from the middle, tipped by up to 25 degrees by chance.
- A leaf's part follows its height: `Z` plus a chance number from -0.25 to 0.25.
  Below -0.25 is LeafLow, above 0.35 is LeafHigh, the rest is LeafMid.
- Stones: two, on opposite sides of the trunk, 0.24 out, 0.30 x 0.22 x 0.20,
  their middles at height 0.05.
- Grass: 14 blades in a ring 0.2 to 0.42 out, 0.035 across and 0.12 to 0.22
  high, each leaning outward by up to 25 degrees, foot on the ground.

Build them all when `BuiltFor` is not `Valley->GetWorldsShown()`: clear the
"once" parts first. Collect the transforms of a part in a `TArray<FTransform>`
and add them with one `AddInstances` call.

### 5. Every frame

Clear the "every frame" parts, then add:

- **The fruit that is growing.** For a plant with `BearSeconds > 0` and
  `LiveFruit < MaxFruit`: one Fruit on the crown, on the side the first camera
  sees (yaw is not turned: direction west-south-west in the simulation,
  `FVec2(-0.75, -0.66)`), 0.50 out from the middle, at height 0.78, all times the
  same plant size as in 4. Its width is
  `0.04 + 0.14 * clamp(TimerSeconds / BearSeconds, 0, 1)`.
- **Fruit** (`EObjectKind::Fruit`): a Fruit 0.20 across resting on the floor, a
  Stalk 0.018 across and 0.06 high on top, and a FruitLeaf 0.09 across beside
  the stalk, tipped 30 degrees. When `RotSeconds > 0` and
  `AgeSeconds > 0.7 * RotSeconds`, use OldFruit for the ball.
- **Made food** (`EObjectKind::Food`): a Bun 0.20 across and 0.12 high resting on
  the floor, and a BunTop 0.15 across and 0.07 high with its middle at 0.10.
- Fruit and food get smaller as they are eaten: multiply every length by
  `0.6 + 0.4 * BitesLeft / Bites`, or by 1 when `Bites` is 0.
- **Toys** (`EObjectKind::Toy`): a Ball 0.32 across resting on the floor and two
  Bands 0.328 across and 0.05 thick round its middle, one level and one upright.

Take places and facings of loose things from `Valley->GetSession()->GetObjectPose`,
as `ASimValleyActor::DrawThings` does. Skip removed objects. Do nothing while the
valley has no world or no session.

### 6. The valley and the game mode

- In `ASimValleyActor::DrawThings`, in the loop over objects, right after `Row`
  is known: when `Row` is `FoodLook`, `PlantLook` or `ToyLook`, `continue`, with
  the comment `// The growth actor draws these.` Leave the table as it is: the
  hand uses its heights.
- In `ASimGameMode::BeginPlay`, spawn an `ASimGrowthActor` and call `SetValley`,
  as for the tree houses.

## Do not

- Do not change the simulation, the save file, the wembits, eggs, beds, gadgets
  or the ground.
- No new assets, plugins or materials.
- Do not start the game. The reviewer does that.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` passes.
- [ ] The report is written and the job is committed.

## Notes for the reviewer

Pictures by day, close and from the first view. That plants stand on their floor
on the tree house deck too. Frame time against the last job.
