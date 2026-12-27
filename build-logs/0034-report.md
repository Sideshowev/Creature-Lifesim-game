# Report: sim/0034-hungry-first

Built on `sim/0033-new-game`. No brief. A pretend player with nothing but a mouse
and a keyboard was let loose on young wembits: sixty frames a second, a mouse
that moves at a hand's speed, and time to react. The question was whether the
play layer is enough to teach with.

## Found

- **It is.** All 96 pretend players taught a young wembit "toy", in 6 lessons on
  average. The design says about ten, over two days of play. A young wembit
  learns faster, and lessons close together do not fade in between.
- **Rubbing teaches an action.** Of 24 wembits that were rubbed at least five
  times for pushing a toy, 20 pushed toys more in the hour after, on average 29%
  of their waking time against 10% before. Sixteen others had gone where there
  is no toy, so there was nothing to reward.
- **Affection could kill.** Of 96 wembits scratched again and again for eight
  hours, two stayed by the hand until they starved, and five had no energy for
  15% of their waking time or more. One of the first two was scratched only
  about twice a minute.

## Done

- **Hunger takes the joy out of a scratch.** From a hunger of 0.6 on, a scratch
  or a word of praise rewards less, down to nothing at the most hunger there is
  (`JoyFadesFromHunger`). It is a rule of the body and not a gene.
- With it, over the same 96, none starved and none was without energy for as
  much as 15% of its waking time. Words took the same 6 lessons.
- Two tests: a starving wembit takes no joy in a scratch, and a word is taught
  from the mouse and the keyboard to the word said back.

## Checked

- 211 tests, 0 failed (2 new), on g++ -O2 with every warning as an error and
  no exceptions or RTTI, on clang++ -O2, and on g++ with the address and
  undefined behaviour sanitizers, with no sanitizer reports.
- SimCheck, short run: 16 of 16 on g++ and clang++, with the same lines on both.
- An older save loads: the new number keeps its starting value.
- The pretend player hung about in the way a real one may not, and it never
  tired. Real players will teach less and more slowly.
- Not checked: the full run of the checks, the Windows compiler and the Unreal
  build.

## Question

Six lessons in under ten minutes is quicker than the ten over two days that the
design has. Should lessons close together count for less, or is it good that a
keen player gets there sooner?
