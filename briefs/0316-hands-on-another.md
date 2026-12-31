# 0316: hands on another wembit's back

For the hands, a wembit's body is round from top to bottom. It is narrower near the shoulders, where the hands of
one that hugs it lie. Partners' palms are about 2 cm off each other, and a baby's 1 to 2.4 cm off its parent.

- `SimWembitAnim.h/.cpp`: each body says how much less round it is near the shoulders.
- `SimWembitActor.cpp` (`HoldsClose`): the round shape narrows toward the highest place where hands lie.

Done when: the palms of partners, and of a parent and its baby, are clearly nearer to the fur on all three bodies
and not deep inside it, and all tests and a full rebuild pass.
