# Job 0301: faces and coats for the new wembits

All of this is for the new wembits only (`-NewWembits`).

## Done

- `Content/Wembit/New`: made again. Both bodies have seven shapes for the face
  (`mouth_smile`, `mouth_frown`, `mouth_small`, `mouth_side`, `brow_up`, `brow_down`,
  `brow_worried`). In the mood animations the upper lids tilt: inner end down when cross, up
  when sad, scared or hungry. Closed lids are darker. Skin and fur can turn gray.
- `SimWembitActor.h/.cpp`: the face follows the mood, and the mouth goes small when it eats
  or talks. Coat and skin lean a bit more than half way to the color in the genes. The coat
  grays with age. The fur is longer or shorter by its gene, and longest on a baby.
- Fur in the shade was dark, blue and grainy. It now gets a share of its own color as light,
  which goes with the daylight: much by day, next to nothing at night, little by lamplight.

## Not done

- Ear size, antennae, tail and dapples do not follow their genes on the new bodies.

## Build

The build and a full rebuild passed. 125 warnings, all C4251 as before. Output in `0301.txt`.

## Tested

- 281 simulation tests, 0 failed.
- Filmed close up on both: calm, happy, hungry, sleepy, bored, in pain, scared and cross; and nine
  ordinary moments by day, at dusk, at night and indoors. Curious was seen in Blender only.
- 5.7 ms for a frame, as in job 0200. Gray coats and short or long fur were not filmed.

## Questions

- Seen and still open: a scared cream one has its hands partly in its face, which is wider
  than the old one's.
