# Creature life sim

A creature life simulation game in Unreal Engine. This repo is where the work
is handed back and forth:

- **Claude** plans the work, writes each job as a brief, and reviews every change.
- **A local model** on the developer's PC writes the code for one brief at a time.
- **The developer** starts each job, runs the game, and has the final say.

The design lives in the scope doc. Where a brief and the scope doc disagree,
stop and ask; do not guess.

## How one job runs

1. Claude adds a brief to `briefs/`, numbered in order (`briefs/0001-short-name.md`).
2. On the PC, make a branch named after the brief: `job/0001-short-name`.
3. Point the local coding agent at the brief. It follows `AGENTS.md`.
4. The agent builds the project and fixes its own compile errors.
5. The agent saves the last build output as `build-logs/0001.txt` and commits.
6. Push the branch and open a pull request into `main`.
7. Claude reviews the pull request against the brief and `reviews/CHECKLIST.md`,
   then either approves it or adds a fix brief (`briefs/0001a-...md`).
8. The developer merges. Claude does not merge.

## Folders

| Path | What it holds |
|---|---|
| `briefs/` | One file per job, written by Claude. `TEMPLATE.md` is the pattern. |
| `reviews/` | The review checklist, and review notes that are too long for a pull request comment. |
| `build-logs/` | The last build output for each job, saved by the local agent. |
| `AGENTS.md` | Standing rules for the local model. |

The Unreal project itself is added when building starts.

## Still to decide

- Unreal version and project layout.
- Whether large binary assets go through Git LFS.
- The exact build command (goes into `AGENTS.md` once the project exists).
