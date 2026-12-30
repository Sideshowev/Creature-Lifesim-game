# Report 0166: sharing a meal, and slapped awake

## Done

- `SimWembitActor.cpp`, `SimWembitAnim`: when two eat the same thing, nobody holds it. It lies between them, and both bend down to it with their arms low. If one held it already, it puts it down when the other begins to eat. A wembit also bends down like this for the first bite of a meal of its own.
- `SimSnaggle.cpp`, `SimWorld.h`, `SimSaveFields.h`: a Snaggle that wakes stays where it is for half a second. A slapped one used to spin round and slide away while it was still lying down. One new saved field at the end of its list.
- `SimSnaggleActor.cpp`: it jumps up quicker when it wakes to run.
- `SimSnaggleTests.cpp`: one new test.

## Not done

- Nothing that the brief asks for.

## Build

`final.ps1` (clean rebuild with the command in AGENTS.md): succeeded, 125 warnings, all C4251, as before. Output in `0166.txt`.

## Tested

- All 272 tests: passed. 16 behaviour checks: passed.
- Filmed in the real game, staged: two grown wembits at one fruit; a bun held and eaten; a raid on a fruit that a wembit holds, where the Snaggle's mouth meets the fruit; a slap of a sleeping Snaggle, before and after the change.
- Not tested: three or more at one fruit, a child and a grown one together, a Snaggle slapped again while it gets up.

## Questions

- May the wembit and Snaggle models go on the public GitHub repository? They are not in this commit.
