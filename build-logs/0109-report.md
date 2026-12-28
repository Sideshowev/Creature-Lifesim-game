# Brief 0109 Report

Written by the reviewer (Claude), who also wrote the brief and ran everything below.

## Done

- `SimScanMemory.h`, `SimHud.h`: by the reviewer.
- `SimScanMemory.cpp`: a sample of the chemicals every five seconds, and the chosen wembit's last eight decisions. By the local model from the reviewer's work sheet, which gave most of the code.
- `SimPlayerController.h`, `SimPlayerController.cpp`: the T, C and M keys, and forgetting the readings when another world opens. Made in the same way.
- `SimHud.cpp`: the three pages. By the local model in the same way. It missed one change, which did not compile, and the reviewer made it.

No module, asset or setting was changed.

## Not done

- Nothing in the brief was skipped.

## Build

- Command: `Rebuild.bat CreaturesLifeSimGameEditor Win64 Development "-project=G:\Life Sim Game\CreaturesLifeSimGame\CreaturesLifeSimGame.uproject" -waitmutex`
- Result: `Result: Succeeded`, no errors. The full log is `build-logs/0109.txt`, with the Windows user name written as `<user>`.
- Warnings: 88, all C4251 in the simulation's headers, the same number as in the jobs before.

## Tested

**Not tested by hand.**

- `run-tests.ps1`: 221 run, 0 failed.
- **Scripted run.** The script pressed the keys, gave the tools directly and spoke to a wembit. It is not in this commit.

| Action | Result |
|---|---|
| T, C and M without the tools | No page opened |
| T with the tool and no wembit chosen | The page said how to choose one |
| K | The kit named the three keys |
| Say `berry` and `hello` to a baby, then T | Both words, each `perhaps a toy` |
| C | Twelve graphs, with 14 samples |
| M | What it looked at, felt and did, two bars, and seven earlier decisions |
| Tab with M open | The page moved to the next wembit, with its own samples and decisions |
| M again | The page closed |

- **Not seen:** a word it is sure of, a full ten minutes of graph, a dead wembit's graph, a word helping a decision, and the readings being forgotten when another world opens.

## For you to try

- Are T, C and M good keys?
- Are the graphs clear enough at this size?

## Questions

1. The card said `Words it knows: 0` while the word log listed two words with `perhaps`. The card seems to count only words it is sure of. Should it say so?
2. The two bars on the brain page were very short for this baby. They are drawn against a full pull of 1. Drawing them against the stronger of the two would be easier to compare, but would hide how weak both are.
