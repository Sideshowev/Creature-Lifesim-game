# Brief 0126a: the right names for places

- **Status:** open
- **Branch:** `job/0126a-place-names`
- **Depends on:** job 0126 and `fix/checks-after-0126`
- **Unreal version:** 5.9

## Goal

The wembit list, the areas page and the event log say where a wembit really is.
Today they use the area numbers of the old test valley, so in a new world a
wembit in the first meadow is "on the Terraces".

## Files

| File | New or existing | What goes in it |
|---|---|---|
| `Source/SimCore/Public/SimOpenValley.h`, `Private/SimOpenValley.cpp` | existing | `NameOfPlace` |
| `Source/SimCoreTests/SimOpenValleyTests.cpp` | existing | One test |
| `Source/CreaturesLifeSimGame/SimHud.cpp` | existing | Uses it. `PlaceName` goes |
| `Source/CreaturesLifeSimGame/SimDeveloperPages.cpp` | existing | Uses it. `AreaName` goes |

## What to build

```cpp
// In namespace SimOpenValley. With its article, as in "the Green". "a hall"
// for an added room, "nowhere" for an area that does not exist.
SIMCORE_API const char* NameOfPlace(const FWorld& World, int Area);
```

- A world with 10 areas or more is an open valley. The first ones had no ramp,
  deck or tree house, which come last. In the order `Build` adds
  them: `the Cradle`, `the Green`, `the Works`, `the south meadow`,
  `the rest cottage`, `the Terraces`, `the east meadow`, `the north meadow`,
  `the Tangle`, `the far meadow`, `the ramp`, `the deck`, `the tree house`.
- A world with fewer is an old one: `the Cradle`, `the Terraces`, `the Works`,
  `the Tangle`.
- Any area after those is `a hall`.
- In the wembit list write `at ` before the name: `Bramble, adult, at the Green`.
- In `ThingName` in `SimHud.cpp`, `EObjectKind::Critter` becomes `a Snaggle`.

## Do not

- Do not save names in the world, or change the order of the areas.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` passes. The new test builds an open valley and compares
      the name of each area in `FOpenValley` with the list above, and does the
      same for `SimWorldKit::BuildTestValley`.
- [ ] `run-checks.ps1` passes.

## Notes for the reviewer

- An old save must keep its old names.
