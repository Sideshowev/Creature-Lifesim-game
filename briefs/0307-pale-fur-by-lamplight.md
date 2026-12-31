# 0307: pale fur by lamplight

At night and by lamplight the new cream wembits look dirty and full of sparks. The noise comes from
how the engine gathers the light around for hair.

In `SimWembitActor.cpp`, only when the new look is on, set these two engine settings:

- `r.HairStrands.SkyLighting.IntegrationType` to 1 (even from every side), where job 0200 set it to 0.
- `r.HairStrands.SkyLighting.SampleCount` to as many directions as the look needs.

Done when: pale and dark fur look clean by day, in the shade, by lamplight and at night, the cost is
measured, all tests pass and a full rebuild passes.
