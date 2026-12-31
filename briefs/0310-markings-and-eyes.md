# 0310: markings and eyes by the genes

On the new bodies a young one gets the color of its coat from its genes, but every cream wembit has the same
green markings, and every wembit the same brown eyes. You cannot see from whom it has them.

- `Content/Wembit/New/Materials`: the materials of the fur, the skin and the eyes get a color and a strength for
  the markings and for the iris. The markings are picked out by the color they were painted in.
- `MI_*_Fur`, `MI_*_Skin`: which of the two ways of painting it is.
- `SimWembitActor.cpp`, `DressFur`: sets them from the genes `MarkingHue`, `MarkingRichness`, `MarkingAmount` and
  `EyeHue`. With the genes a body was drawn for it looks just as it was drawn. The farther from there, the more
  it shows. On the russet one the pale parts take on only a breath of it, as its face is one of them.
- `BodyOf`: hues are compared round the color wheel, where red lies at both ends.

Done when: ten wembits side by side with other genes show them, one with the drawn genes looks as before, all
tests and a full rebuild pass.
