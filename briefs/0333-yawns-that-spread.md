# 0333: yawns that spread

A sleepy wembit yawns now and then, all by itself. Among friends a yawn goes round.

- `SimWembitActor`: when a yawn is at its widest, each wembit within 4.5 m that has the yawner before it may catch it
  (chance 0.55) and yawns 1 to 3 seconds later. A caught yawn goes on with half of that chance. No one catches a yawn
  within 30 seconds after its own, while asleep, scared or cross, or with its mouth at something.

This is only for show. Nothing in the simulation knows of it. The others are looked through once for each yawn, not in
each frame.

Done when: awake wembits are seen to yawn after a sleepy one, one that looks away does not, and all tests and a full
rebuild pass.
