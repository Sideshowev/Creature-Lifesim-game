# Report 0196: soft edges to the fur

## Done

- The three fur materials: every hair is drawn from both sides, and Unreal turns the light round for
  the side that is seen from behind. Along the outline most hairs are seen from behind, so they went
  black beside fur in full sun. The normal is now turned back, so a hair is lit as its skin.

## Not done

- The fur at the very edge is still made of single hairs. In a small window their tips break into dots.
- The Snaggle's fur has not been looked at.

## Build

The clean rebuild (`build-logs/0196.txt`) passed with the 125 warnings of before, and all 281 tests pass.
No code was changed. The model files hold no user name and no folder.

## Tested

All 22 actions were filmed before and after, and the ears, the tail and the body looked at close up:
the black spikes along the lit edges are gone.

## Questions

None.
