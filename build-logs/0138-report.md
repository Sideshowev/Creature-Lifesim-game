# Report 0138: wembits turn round to whoever wants them, and a death is not a sleep

## Done

- `SimWembitActor.h/.cpp`: `FindWhoWantsIt` and `TurnAside` are new. The limp body and
  the sinking are in `Tick`.

## Not done

- The turn is only shown. In the simulation the wembit still faces the way it did, so it
  does not see what it turned to.
- One that is walking, eating, carrying or asleep does not turn round.
- Other wembits do not mourn.

## Build

`Rebuild.bat CreaturesLifeSimGameEditor Win64 Development` passed. The output is
in `0138.txt`: 125 warnings, all C4251, as before.

## Tested

- Simulation tests: 241 run, 0 failed. Nothing in the simulation changed.
- A test script, not in this commit, filmed the hand speaking behind a wembit, a slap from
  behind, and a death. The script set the health to nothing and moved the time of death,
  as a body stays for 5 minutes.
- The body was filmed until about 3 seconds before it goes, when it was half in the ground.
- Not tested: a scratch or a blow from behind, a wembit speaking behind another, a death
  on a floor indoors or in a tree house, where a body may show below the floor.

## Questions

- None.
