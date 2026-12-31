# 0324: awake wembits keep off a sleeper's body

On screen an awake wembit makes way for a sleeper, but for the place of its feet. The body lies to the right of them,
so the awake one can stand in the middle of it.

- `SimWembitActor.h/.cpp`: awake wembits keep away from the middle of the body as it is drawn. A sleeper itself keeps
  its body, and not its feet, off fruit and toys. Drawing only.

Done when: an awake wembit beside a sleeper stands less than 5 cm into it at worst in the film of the nine moments, and
all tests and a full rebuild pass.
