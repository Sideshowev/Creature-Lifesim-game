# Report 0133: wembits react to the hand and to each other

## Done

- `SimWembitActor.h/.cpp`: notices a touch, a blow and a voice, and where each comes
  from. The mood changes at once with a touch of the hand.
- `SimWembitAnim.h/.cpp`: the movements for enjoying, flinching and listening.

## Not done

- A wembit turns only its head to a speaker. One with its back to the speaker does not
  look round.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0133.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 241 run, 0 failed. Nothing in the simulation changed.
- A test script, not in this commit, scratched and slapped one wembit twice each, froze
  the world and took pictures. It also put three wembits round one that spoke by itself.
  Two of the three looked at it. The third stood with its back to it.
- 3.7 ms a frame with 9 wembits.
- Not tested: the movements seen in motion; a blow from another wembit; the caretaker
  who speaks; a scratch while it carries something.

## Questions

- None.
