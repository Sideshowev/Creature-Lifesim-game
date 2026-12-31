# 0319: a sleeping wembit lies on the ground

Asleep on its side a wembit is lifted by one number, made for the old body. The new ones float, their lower ear goes
through the bed or the ground, and their tail stands up in the air.

- `SimWembitAnim.h`, `SimWembitAnim.cpp`: each build says how much lower it lies, how far its head leans to the
  ground, and how far its tail turns. The ear it lies on folds back along the ground. Only joints turn.
- `SimWembitActor.cpp`: the lying height uses the number of the build.

Done when: on all three bodies the trunk and the head of a sleeper touch the ground, no ear stands through a bed,
no tail stands up, and all tests and a full rebuild pass.
