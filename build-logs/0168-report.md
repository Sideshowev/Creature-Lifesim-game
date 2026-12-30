# Report 0168: hugging what it carries

## Done

- `SimWembitActor`, `SimWembitAnim`: a carried thing is drawn against the belly, with the arms round it, wider for a ball than for a fruit. The body leans back a little. A baby holds a big thing just off the ground.
- `SimGrowthActor.cpp`, `SimEggActor.cpp`, `SimValleyActor.cpp`: fruit, buns, toys, eggs and tools are drawn where the wembit holds them.
- `SimWorld.cpp`: a wembit turns to a thing when it picks it up.
- `SimWorldTests.cpp`: one new test, for that turn.

## Not done

- A pushed fruit still glides without turning. It is small and hard to see in play.

## Build

`final.ps1` (clean rebuild with the command in AGENTS.md): succeeded, 125 warnings, all C4251, as before. Output in `0168.txt`.

## Tested

- All 274 tests: passed. 16 behaviour checks: passed.
- Filmed in ordinary play, nothing staged: 24 random moments over about ten minutes of the world, from which the carrying was picked. After the change: eight walks with a fruit (the camera was partly inside a bush in one) and three balls picked up, live from a second before.
- Filmed staged: a fruit, a ball and an egg, held by grown wembits, and a fruit held by a child.
- Also seen, for 0167: a hit ball rolls and turns well; a ball that was turned aside rolled off, in the open where no wall was in the picture.
- Not tested: a baby that carries something, a tool or a bun in the arms, a ball carried through a doorway. Whether a wembit really picked things up behind its back before the turn was added is not sure: the film that suggested it had jumped ahead in time.
- A big ball hides much of the wembit when it is seen from the front.

## Questions

- May the wembit and Snaggle models go on the public GitHub repository? They are not in this commit.
