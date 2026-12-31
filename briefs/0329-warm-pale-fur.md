# 0329: pale faces stay warm under a dark coat

On russet wembits with a dark coat the pale fur of face and belly turns olive, because the color of the coat goes over
it in full. The skin around the nose and the eyelids stay pale, so the face looks patched.

- `M_NewWembit_Fur`, `M_NewWembit_Skin`: a second color, `PaleTint`, for the pale parts of the russet one.
- `SimWembitActor.cpp`: it is 35 % of the way from no color to that of the coat.

The cream one stays as it is. Done when: face and belly of a dark one look warm in daylight and in lamplight, and all
tests and a full rebuild pass. No Windows user name or folder path is in the files.
