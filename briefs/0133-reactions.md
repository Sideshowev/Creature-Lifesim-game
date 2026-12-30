# Brief 0133: wembits react to the hand and to each other

- **Status:** open
- **Branch:** `job/0133-reactions`
- **Depends on:** brief 0132
- **Unreal version:** 5.9

## Goal

A wembit shows at once that it was scratched, slapped or spoken to.

## Files

- `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: `SimWembitActor.h/.cpp`,
  `SimWembitAnim.h/.cpp`.
- `build-logs/0133.txt` and `-report.md`.

## What to build

- A scratch: it leans its body and head into the hand, and its tail wags.
- A slap, or a blow from another wembit: it shrinks away from where that came from,
  with flat ears and its arms before its face.
- The happy or cross face comes with the touch. It used to come up to 3 seconds late.
- Somebody speaks within its hearing: it pricks up its ears and looks at the speaker,
  or at the hand when the caretaker speaks. It does not look over its own shoulder.

## Done when

- Pictures show a scratch, a slap and wembits that listen.
