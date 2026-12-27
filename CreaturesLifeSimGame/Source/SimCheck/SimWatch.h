// Watching: runs one world for a while and writes down everything the
// inspection views show (scope doc, Step 11), following one creature.
//
//   SimCheck --watch HOURS [--world FILE] [--creature ID] [--save FILE]
//
//   --watch     How many hours of play to run.
//   --world     Start from this saved world. Without it, a new test valley
//               with six young founders.
//   --creature  Which creature to follow. Without it, the first one living.
//   --save      Save the world here at the end.
//
// It writes, in the output folder:
//
//   watch-page.html      All of the below on one page, with a map of the valley
//                        that plays the run back. Open it in a browser.
//   watch-events.csv     The event log.
//   watch-graphs.csv     The world graphs, one line for each hour.
//   watch-chemistry.csv  The creature's twelve chemicals, every ten seconds.
//   watch-decisions.txt  One plain line each time it turns to something else
//                        or does something else, and why.
//   watch-words.csv      Its words at the end, or when it died.
//   watch-brain.csv      Its brain's cells at the end, or when it died.
//   watch-genomes.csv    Its genes, and those of every creature hatched
//                        during the run, beside their parents' genes.

#pragma once

#include <cstdint>
#include <string>

struct FWatchOptions
{
	double Hours = 0.0;
	std::string WorldFile;
	std::string SaveFile;
	std::string OutDir;
	int CreatureId = -1;
	std::uint64_t Seed = 1;
};

// Returns the program's exit code: 0 when the run was made and written out.
int WatchWorld(const FWatchOptions& Options);
