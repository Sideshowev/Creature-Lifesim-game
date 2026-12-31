# Job 0304: hands on bodies

## Done

- `SimWembitAnim.h/.cpp`: a new kind of hold, `Belly`. Hungry, both palms go round on the belly.
  Hurt, the left palm holds the left side and the right one is laid across. In a hug the heads tip
  aside and the parent holds its own up.
- `SimWembitActor.h/.cpp`: `HoldsClose` puts the arms of a parent and its baby round each
  other. A parent sits down to hold a baby that is much smaller. How near they come goes by
  their size, where it was the same for all.

## Not done

- An ear scratch still touches the side of the head and not the ear. The arms are too short.

## Build

A full rebuild passed. 125 warnings, all C4251 as before. Output in `0304.txt`.

## Tested

282 tests, 0 failed. The behavior checks were not run, as the simulation did not change. Filmed from
all sides, both new coats and the old look. From the middle of the palm to the skin below the fur:

- Belly rub: middle 0.45 to 0.6 cm of the model (old look 0.55 to 1.2).
- Hurt side: middle 0.4 to 1.0 (old look 0.3 to 1.8, most of it into the fur).
- Hug, new bodies: a grown parent 0.5 to 0.7 cm. A parent that is hardly grown up to 1.5. Babies 0.8 to 2.4.

So these are over the half centimeter that things in the hands keep to. On the new bodies the fur
covers it.

## Questions

- Up close the antennae of a baby can go through the brow of a big cream parent.

## Added later

As first pushed, this branch and 0305 did not build from a fresh copy: `SimWembitAnim.cpp` and
`SimWembitActor.cpp` both had a `TorsoTall` and a `TorsoBelow`. Unreal compiles changed files on their
own and the others merged, so the full rebuild before the push did not show it. The names in
`SimWembitAnim.cpp` are changed, and a build with all files merged (`-DisableAdaptiveUnity`) passed.
