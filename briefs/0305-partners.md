# 0305: wembits stay together

The developer wants wembits to form lasting partnerships.

In the simulation (`SimWorld.h/.cpp`, `SimSaveFields.h`):

1. Two that mate become partners, if neither has a living one. They stay so until one dies.
2. While both can still breed, a partner mates with nobody else. When one is too old, the
   other is free to, and they still stay together.
3. With nothing better to do, one keeps to its partner for about half of the time. Every few
   minutes two that are at ease embrace. By night one sleeps beside the other, in the same bed if there is room.
4. A partner that dies is mourned as long as kin.
5. A male that has wanted to mate for 2 hours, with no free female about, loses the urge for 2 hours.
6. All of it is saved. Older saves still load.

In the game (`SimWembitActor.cpp`): partners that stand together look at each other, and
look happy.

Tests in `SimBreedingTests.cpp`. Done when: all tests and all behavior checks pass, wembits do not
die out or grow too many in long runs, and a full rebuild passes.
