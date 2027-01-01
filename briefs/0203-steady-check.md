# Brief 0203: a check that wembits know where they are going

- **Status:** open
- **Branch:** `gserver/0203-steady-check`
- **Depends on:** job 0350
- **Unreal version:** not used. This job touches no Unreal code.

## Goal

A rested wembit turns back while it walks about 190 to 300 times in a waking
hour. About a third of that is games of tag, which is right. More than half is
changing its mind, and the worst of it is turning back again within two metres.
It looks as if it does not know what it wants. This job adds a check that
measures it, so that the next job can lower it and every later job keeps it low.
Nothing about the wembits changes in this job.

## Files

Only these files may be created or changed.

| File | New or existing | What goes in it |
|---|---|---|
| `CreaturesLifeSimGame/Source/SimCheck/SimCheckMain.cpp` | existing | one function, one entry, the list in the top comment |
| `.github/workflows/checks.yml` | existing | 16 becomes 17 in the job's name |
| `build-logs/0203.txt`, `build-logs/0203-report.md` | new | output and report |

## What to build

### 1. The function

Add this right after `CheckNewGame`, in its style:

```cpp
void CheckSteady(const FOptions& Options, std::vector<FCheckResult>& Results)
```

`Check.Name` is `"Knows where it is going"`. `Check.PassesWhen` is
`"A rested wembit seldom changes its mind and turns back again within two metres."`

Games: 2, or 4 when `Options.bFull`. Hours for each: 10, or 15 when `bFull`.
For each game:

1. `FWorld World(Options.Seed + 950 + Game, CheckRules());`
2. Build the valley with `SimOpenValley::Build(World)` and add the Snaggle with
   `SimOpenValley::AddSnaggle`. Include `SimOpenValley.h`.
3. Add six wembits at the middle of the Cradle (`Valley.Places.Cradle`):
   `SimGenome::MakeStarter(I % 5)`, female when `I` is even, male when odd.
4. Call `World.Step()` until the hours are over. At every tenth step
   (`World.GetStepCount() % 10 == 0`) look at each wembit as below.

Keep a record for each wembit, found by its `Id` (a `std::map<int, FTrack>` is
fine): where it was at the last look, its last move, the step of that move,
metres walked since its last turn, its last wander goal, and two flags: it has
a last move, and it was in a game at that move.

At each look:

1. Skip a dead wembit.
2. If it sleeps, or its tiredness is 0.2 or more
   (`GetChemistry().GetDrive(EDrive::Tiredness)`), forget its last move, store
   where it is, and go on to the next wembit.
3. Count one look.
4. `Move` is where it is now minus where it was. Store where it is now.
5. If `Move` is 0.05 metres long or less, go on to the next wembit.
6. It **turned back** if it has a last move, that move was at most 40 steps ago,
   and the cosine between the two moves is below -0.5.
7. If it turned back, sort the turn:
   - It is a **game** if it is in a game now (`PlaysWithId` is not
     `SimWorld::NoCreature`) or was at the last move.
   - Else it is an **arrival** if it wandered at the last move and wanders now
     (`GetAction() == EAction::Wander`) and its `WanderGoal` is another point
     than at the last move. Keep one more flag for "wandered at the last move".
   - Else it is a **change of mind**. If it had walked less than 2 metres since
     its last turn, it is also a **quick** one.
   - Then set the metres since its last turn to zero.
8. Add the length of `Move` to the metres since its last turn. Store the move,
   the step, the goal and the flags.

There are 7200 looks in an hour, so a count becomes "in a waking, rested hour"
as `7200.0 * Count / Looks`. If `Looks` is 0, the game fails.

A game is ok when it has fewer than 110 quick changes of mind in an hour. The
check passes when every game is ok. Write one line for each game:

```
game 1 ok : in a waking, rested hour it turned back 230 times: 75 in games, 30 on getting there, 125 on changing its mind, 50 of those within two metres
```

### 2. The entry

Add `{"steady", CheckSteady},` after `newgame` in `Entries`, and `steady` after
`newgame` in the list of names in the comment at the top of the file. The
comment there says which checks there are: add "and one on walking steadily".

## Do not

- Do not change anything in `SimCore`.
- Do not lower or raise the limit of 110 to make the check pass. If it fails,
  report the numbers.

## Done when

- [ ] `run-tests.ps1` passes: 287 tests, 0 failed.
- [ ] `run-checks.ps1 --only steady` passes, twice with the same numbers.
- [ ] With seed 1 the two games have 85 and 60 quick changes of mind in an hour,
      give or take one. Other numbers mean that a step above was read differently.
- [ ] Seeds 3 and 5 (`--seed N`) were run too. The report lists all six games:
      they are the mark that the next job has to beat.
- [ ] It takes less than two minutes.
