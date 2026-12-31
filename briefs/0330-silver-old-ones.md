# 0330: old wembits turn a warm silver

On old wembits the fur turns a cold gray, while the skin under it stays yellow. The chin and the nose look stained.

- `SimWembitActor.cpp`: the fur of an old one loses a little less of its color, the skin and the eyelids more.
- `M_NewWembit_Skin`: how gray the skin gets depends on what is painted there: pale parts most, the dark coat as much
  as the fur over it, the pink nose least.

Done when: fur and skin match on old ones of both coats, the nose is still pink, young ones look as before, and all
tests and a full rebuild pass. No Windows user name or folder path is in the files.
