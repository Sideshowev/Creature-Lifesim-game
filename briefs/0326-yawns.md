# 0326: tired wembits yawn

The new wembits can open their mouth since 0325. So far they yawn only in the stretch after a sleep.

- `SimWembitAnim.h/.cpp`, `SimWembitActor.h/.cpp`: an awake wembit that is tired enough to show it yawns every 11 to
  26 seconds: head back, eyes shut, mouth wide open, for 2.6 seconds. Not while it eats, talks, pants, washes or
  flinches. The old body does it with the small mouth it has. Drawing only.
- `build-logs/0325-report.md`: say what was seen since of panting, cheering, scolding and fear.

Done when: a tired wembit is seen to yawn, and all tests and a full rebuild pass.
