# 0308: fur and bodies from afar

A valley full of the new wembits costs too much time for each picture. Their fur is drawn with every
hair at any distance, and their bodies have about 220,000 points each and no simpler version.

In `Content/Wembit/New`, for both the russet and the cream one:

- Fur (`G_*_Fur`): four levels, with fewer and thicker hairs the smaller a wembit is on the screen.
- Body (`SK_*`): four levels made by Unreal, each with about half the points of the one before. The
  bones and the shapes of the face stay.

No code changes. Done when: frame time is measured before and after with 24 wembits at several distances,
and no change of level can be seen when backing away.
