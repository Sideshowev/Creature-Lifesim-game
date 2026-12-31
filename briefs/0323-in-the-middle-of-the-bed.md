# 0323: asleep in the bed, not over its edge

A wembit asleep in a bed is placed by its feet. Its body lies to the right of them, so on some sides of the bed the
head hangs in the air beside it.

- `SimWembitActor.cpp`: the middle of the body goes at most 0.2 m from the middle of the bed. If another sleeps
  there it takes another side of the bed. One that lies already does not change sides. Drawing only.

Done when: no head of a sleeper in a bed is farther from the middle than the bed reaches, on the old and the new
bodies, and all tests and a full rebuild pass.
