# 0327: fur on the eyelids, and eyes that shut fully

Shut eyelids are smooth and of one color, like eggshells in the fur. Between them a thin line of the eye still shows.

- `Content/Wembit/New/Materials`: a picture of short fur made by our own script, `T_NewWembit_LidFur`, and a material
  `M_NewWembit_Lid` that lays it over the lids as seen from ahead. `MI_*_Blink` and `MI_*_Lid` use it, in lighter and
  warmer colors.
- `SimWembitAnim.h/.cpp`: `LidsPast`: when shut, the lower lid comes up more and the upper one goes down a little less.
  The old body stays as it is.

Done when: no eye shows between shut lids from ahead on both coats, the lids look like short fur, and all tests and a
full rebuild pass. No Windows user name or folder path is in the files.
