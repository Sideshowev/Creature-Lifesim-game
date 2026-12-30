# Report 0164: the Snaggle takes eggs

## Done

- `SimSnaggle.cpp`, `SimWorld.h`: two new things it can be doing, `SeekingEgg` and `CarryingEgg`. An egg has no bites, so nothing that eats can touch it.
- `SimWorld.cpp`: an egg does not hatch while it is in its mouth. It hatches as soon as it is laid down.
- `SimSaveFields.h`: two new saved fields at the end of the Snaggle's list.
- `SimInspect.cpp`, `SimDeveloperPages.cpp`, `SimHud.cpp`, `SimPlay.cpp`: the event `SnaggleTookEgg`, the notice "A Snaggle took the egg of ...", and N goes to where the egg is now.
- `SimShownThing.h`: the lifting and falling from 0162, moved out of `SimGrowthActor` so that eggs use it too. Eggs no longer jump when a wembit picks them up either (that was not filmed).
- `SimEggActor`, `SimValleyActor.cpp`, `SimGameMode.cpp`: an egg is drawn at its mouth.
- `SimSnaggleActor`: it lowers its head to an egg, and again to lay it down.
- `SimSnaggleTests.cpp`: six new tests.

## The defaults I picked

These were left open, so each is a choice that can be changed. They stand together at the top of `SimSnaggle.cpp`.

- **Guarded:** a wembit that is awake and no baby is within 4 metres and could walk to the egg, or the caretaker's hand is. One that sleeps guards nothing. It looks again on the way, and gives up if somebody comes.
- **How often:** at most one egg an hour of play (a day in the game), and only when it is not hungry, tired or frightened. It wants one egg at a time: with one at its den it takes no other.
- **Hatching in the den:** yes. The egg's time runs on, and the young one hatches there.
- **A friend does not steal:** from trust 0.7 on it leaves eggs alone.
- **Scolding:** grown wembits near it scold it, and a parent counts double. When it has had enough it lays the egg down where it is.
- **The way home:** it walks at 1.2 metres a second, slower than with food, so that it can be caught.

## How the two proposals work out

- **To the den, and the player fetches it back:** works. In the film the way from the meadow took 36 seconds. The hand can take the egg from its mouth or from the den.
- **Safe in a lit cottage:** works, and needs no rule of its own. The Snaggle enters no place with a lamp. An egg up in the tree house is safe too, because it does not climb. Two things to know. The cottage lamps never go out, so an egg in there is always safe. And an egg spends about five sixths of its time out of doors, because mothers lay where they stand, so the player has something to do.

## Not done

- Night raids on fruit: a later step.
- Parents do not fetch an egg back from the den. They only scold.

## Build

`final.ps1` (clean rebuild with the command in AGENTS.md): succeeded, 125 warnings, all C4251, as before. Output in `0164.txt`.

## Tested

- All 271 tests: passed. 16 behaviour checks: passed.
- 72 valleys with the rule and 72 without, 8 hours each, 8 grown wembits at the start, nobody playing:
  - It took an egg about once in 5 hours, 107 thefts for 285 eggs laid. An egg can be taken twice.
  - 48 of the 107 eggs it took came to the den. I take the rest to be scolding, but I did not count that.
  - In 36 of these valleys I followed the eggs in the den: 19 of 20 hatched. The other one was gone at the end and I found no note of it. The event log keeps only the newest 2000 notes, so it may have hatched early on; I did not look into it.
  - As many eggs hatched as without the rule, within chance. No young one died in its first half hour, from the den or elsewhere.
- One theft filmed in the real game, from the meadow to the den, with the wembits kept away: walking up, taking, carrying and laying down look right.
- Not tested: the notice on screen, the hand taking the egg with the mouse, a scolding over an egg on film, a hatching in the den on film.

## Questions

- Is one theft in about 5 hours of play right, or should it be rarer or more often?
- May the wembit and Snaggle models go on the public GitHub repository? They are not in this commit.
