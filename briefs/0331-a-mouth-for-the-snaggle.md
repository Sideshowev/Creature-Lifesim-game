# 0331: a mouth for the Snaggle

The Snaggle growls, eats and carries eggs with its mouth shut. The egg floats before its nose.

- `Content/Snaggle`: the skin of `SK_Snaggle` is cut along the lip line. Behind it are a pocket, a tongue and blunt
  teeth, with their own colors (`MI_Snaggle_*`). A new shape, `mouth_open`, lowers the chin. The tusks and all bones
  stay where they are.
- `SimSnaggleActor`: it opens its mouth to growl, to charge, to bite and chew, to yawn when it stretches, to pant at a
  gallop, when it flinches, and round an egg. It tells the valley where its jaws are, by the bone of its head.
- `SimValleyActor`, `SimEggActor`, `SimGrowthActor`, `SimWembitActor`: an egg is held by its thin end, and lies
  forward from the mouth. Fruit is held between the jaws too. What was only for the old place is taken out.

- The materials of the Snaggle and of the new wembits get the mark that they are used on shapes that change. Without
  it a finished game would draw those bodies in plain gray.

Only what is drawn changes. The egg stays whole, as the rule says.

Done when: the mouth is seen open in a growl, a yawn and round an egg, no seam shows when it is shut, no bone moved,
and all tests and a full rebuild pass. No Windows user name or folder path is in the files.
