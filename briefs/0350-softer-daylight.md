# 0350: Softer daylight (proposal for GSERVER)

For GSERVER, which has the world: take it over under a number of your own. The
main PC changed no world file for it.

Beside the Blender model, the biggest gap left in the wembits is the valley's
daylight: one hard sun, little light from the sky, cold shade.

## Tried on the main PC, in a film only

Set from a test script on the components of `ASimSkyActor`, clear day, close up:

| | now | tried |
|---|---|---|
| Sky light, intensity | 1 | 5.0 |
| Sky light, color | white | 1.0, 0.90, 0.78 |
| Sun, color | white | 0.62, 0.53, 0.42 |
| Sun, source angle | default | 5 degrees |

The color of the sun also makes it weaker, to a little over half. Exposure was not
changed.

Seen: softer and warmer light, shadows with soft edges, leaves no longer nearly
black, white fur keeps its detail. The sky itself turned darker and grayer.

With the sky light at 2.6 and the color of the sun unchanged, the difference was
small.

## Not tried

- Morning, evening and night. The sky light also works at night: fade its
  strength with the daylight, or the night gets too bright.
- Frame time, and a bluer or brighter sky.

## Done when

- By day the wembits look soft and warm close up, and nothing burns out to white.
- Night is as dark as before.
- All tests pass and the frame time is no worse.
