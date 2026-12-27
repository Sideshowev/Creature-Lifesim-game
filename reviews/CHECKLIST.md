# Review checklist

What Claude checks on every pull request, in this order. A change passes only
when every line that applies is true.

## 1. It is the job that was asked for

- [ ] Only the files listed in the brief changed.
- [ ] Every item under "Done when" is met, and the report says how it was checked.
- [ ] Nothing in the brief was skipped without being named in the report.
- [ ] Nothing was added that the brief did not ask for.

## 2. The build is real

- [ ] `build-logs/NNNN.txt` is present, is from this change, and ends without errors.
- [ ] No new warnings.
- [ ] No code was commented out, stubbed, or deleted to get the build through.

Claude cannot compile or run Unreal, so this log is the only compile check.
If it is missing or does not match the diff, the change goes back.

## 3. It is correct

- [ ] The logic does what the brief describes, including the edge cases.
- [ ] Numbers, units and ranges match the brief and the scope doc.
- [ ] Simulation code gives the same result for the same inputs and seed.
- [ ] Simulation-core code builds and passes its tests without the engine.
      (Claude builds and runs this part itself.)

## 4. It is safe Unreal code

- [ ] Every engine class, function and macro used exists in the project's Unreal version.
- [ ] `UObject` pointers held as members are `UPROPERTY()`.
- [ ] Reflection macros and `GENERATED_BODY()` are used correctly.
- [ ] New module dependencies are in the `.Build.cs` file.
- [ ] No per-frame work that will not hold up with many creatures.
- [ ] No raw pointers to things that can be destroyed without a validity check.

## 5. It fits the game

- [ ] It matches the design in the scope doc.
- [ ] It does not give the player powers the design rules out.
- [ ] Names follow the project's and Unreal's conventions.

## Outcome

- **Pass:** Claude approves the pull request. The developer merges.
- **Fix:** Claude writes a fix brief naming each problem and where it is.
- **Stop:** the brief itself was wrong. Claude rewrites the brief; the branch is dropped.

Things only the developer can check, because they need the running game
(how it looks, feels and performs), are listed in the review as "for you to
try".
