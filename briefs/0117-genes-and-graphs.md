# Brief 0117: the genome view and the world graphs

- **Status:** open
- **Branch:** `job/0117-genes-and-graphs`
- **Depends on:** brief 0116
- **Unreal version:** 5.9

## Goal

Two more views for developer mode (scope doc, Step 11). Genome view: "Every
gene and its value, side by side with the parents". World graphs: "Population,
births, deaths and their causes, and food over time".

## Files

All in `CreaturesLifeSimGame/Source/CreaturesLifeSimGame/`: new `SimGenePage.h`,
`SimGenePage.cpp`, `SimWorldGraphs.h` and `SimWorldGraphs.cpp`;
`SimSettingsPage.cpp`, `SimPlayerController.h`, `SimPlayerController.cpp`,
`SimHud.h`, `SimHud.cpp`. Also `build-logs/0117.txt`, `build-logs/0117.png` and
`build-logs/0117-report.md`.

## What to build

1. In developer mode X lists every gene of the chosen wembit: its name and
   value, its range, and the same gene in the mother and father while their
   bodies are in the world. An instinct reads as a plain sentence.
2. In developer mode J draws a graph for each hour of play: living wembits,
   eggs, food, hatchings, and deaths by each cause. At most the newest 240 hours.
3. Out of developer mode both keys do nothing.

## Do not

- No change to the simulation or the save. The pages only read.

## Done when

- [ ] The Unreal build ends with `Result: Succeeded`, with no new warnings.
- [ ] `run-tests.ps1` still passes.
- [ ] In a scripted run the genes of a child show beside both its parents', and
      the numbers under the graphs match the world's own samples.

## Notes for the reviewer

- A parent's genes are known only while its body is in the world. That is a
  limit of the simulation's reading, not of the page.
