# Job 0305: wembits stay together

## Done

- `SimWorld.h/.cpp`: two that mate become partners until one dies. While both can still breed they
  mate with nobody else. With nothing better to do they keep near each other for about half of
  the time. Every 3 minutes two that are at ease and within 4 meters come together and embrace. By
  night one sleeps beside the other. A partner is mourned as long as kin.
- A male that has wanted to mate for 2 hours while no free female lives loses the urge for 2 hours,
  or until there is one.
- `SimSaveFields.h`: three new fields at the end of the list. Older saves should load, as the steps
  there say. No older save was loaded to try it.
- `SimWembitActor.cpp`: partners that stand together look at each other, and put their arms round each
  other in an embrace.
- `SimBreedingTests.cpp`: five new tests.

## Not done

- Nothing in the brief was left out.

## Build

A full rebuild passed. 125 warnings, all C4251 as before. Output in `0305.txt`.

## Tested

- 287 tests, 0 failed. 16 behavior checks, 0 failed. The breeding check also passed with three pairs.
- 12 new games of 100 hours before and after: 19.5 and 18.8 wembits lived in each, 14.3 and 13.9 at a
  time after hour 60, and one starved in all 12 games both times.
- The long population check, 240 hours in two valleys: 5 deaths of hunger before, 0 after.
- The embrace was filmed in the old look and the new one.

An existing test was changed. `Breeding_ABabyKeepsToItsMotherAndParentsToTheirEgg` asked that a
baby is near its mother more than twice as long as a stranger is. It failed: partners stand
together, and that draws others too. The baby itself was near her longer than before (51,890
seconds against 47,065, measured during the work). The test now makes the parents partners, asks for one and a half
times as long, and also asks that the baby is near her for more than half of the time.

The first version of the rule for lonely males also held for males with a partner, and three pairs had 0
or 1 young. The breeding check found it, and it is mended.

## Questions

- The night bed beside a partner has no test of its own and was not filmed.
