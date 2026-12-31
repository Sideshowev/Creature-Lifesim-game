# 0306: the Snaggle takes eggs more often, and one starter is dark

Both are the developer's answers of December 30.

1. The Snaggle takes an unguarded egg about once in 2 to 3 hours, where it was once in 5
   if there are eggs enough for it (`SimSnaggle.cpp`). The rule stays: only an egg that nobody guards, always whole, never
   out of a lit cottage. It warns, charges and strikes no more than before.
2. One of the five starters gets a truly dark coat (`SimGenome.cpp`), which its young inherit.
   The new russet body shows it (`DressFur` in `SimWembitActor.cpp`).

Done when: both are measured over many new games, all tests and behavior checks pass, a full
rebuild passes and the dark one looks good on film in both looks.
