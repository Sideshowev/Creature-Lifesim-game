# 0343: The same wembit on every computer

On the Low and Medium quality settings the engine shows simpler wembits than
fit the distance. Close up that gives angular outlines, a hard edge around the
face and dotted eyelids. The developer wants the same look on every computer.

## Do

- The size on the screen alone decides which version is shown: the new look
  sets `r.SkeletalMeshLODBias` to 0 and its own sizes for skin and fur.
- Finer simple versions of the fur.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/SimWembitActor.cpp`
- `CreaturesLifeSimGame/Content/Wembit/New/*/SK_*_Shell.uasset`

## Done when

- The build and all tests pass.
- Side by side at Low, Medium and Epic the wembits look alike close up.
