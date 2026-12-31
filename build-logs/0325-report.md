# Job 0325: a mouth that opens

## Done

- `SK_Russet`, `SK_Cream`: the skin is cut along the lip line, with the lips 0.08 mm apart (Unreal joins points in the
  same place). Behind it is the inside of a mouth with a tongue. New shape `mouth_open`. Made in Blender.
- `MI_*_Mouth`, `MI_*_Tongue`: new, from the material the paw pads use.
- `G_*_Fur_Binding`: made anew for the changed bodies.
- `SimWembitActor.h/.cpp`: `ShowFace` takes how far the mouth is open. It opens for bites, words, panting, cheering,
  scolding and a yawn, 0.35 when scared, 0.12 when curious.

## Not done

- The inside of the mouth does not follow the coat color of its owner.
- The old body has no such mouth and is unchanged.
- The antenna balls and the fur inside the cream ear were left as they are.

## Build

A full rebuild passed with all files merged (`-DisableAdaptiveUnity`). 125 warnings, all C4251 as before.
Output in `0325.txt`.

## Tested

- 287 tests, 0 failed.
- Close pictures of both coats at 3840 x 2160, shut and open to different shares, from ahead and from the side.
- The film of nine ordinary moments: opened to at most 0.99 in a yawn, 0.50 talking, 0.56 eating, 0.77 otherwise.
- Panting, cheering, scolding, fear, talking and eating were seen with an open mouth on both coats after this job was
  pushed, in close pictures made for 0326. At most 0.64, 0.83, 0.76, 0.31, 0.58 and 0.59.
- The card's time for the changed bodies was not measured. They have about as many points as before.
- The model files were checked for user names and folder paths. They loaded in the game after that.
- The behavior checks were not run. Nothing in the simulation changed.

## Questions

- None.
