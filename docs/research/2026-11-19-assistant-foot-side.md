# Assistant: preferred foot and formation lane

Original PE 3.9.68 SHA-256 validated with tools/recomp/pe.py. Read the
following native code with Capstone before using these fields:

- 0x5b7e60, specifically 0x5b81d0..0x5b820c: maps side bits to lane indices:
  0x80 = 0, 0x100 = 1, 0x200 = 2, 0x400 = 3, 0x800 = 4. The following
  coordinate arrays place them progressively left to right (0x5b8281..0x5b829c,
  0x5b8304..0x5b831f). Thus 0x100/0x400 distinguish left/right central slots.
- 0x5b3560, 0x5b3640..0x5b36c6: the position setter searches the mask table
  at 0x9cc368 and calls 0x5b7e60. The table includes 0x104/0x204/0x404,
  0x110/0x210/0x410, etc. Use these masks, not the displayed DC/MC string.
- 0x879ed8..0x879f4f (comparison preferred-foot text): player record is
  staff+0x61; right strength at +0x30, left strength at +0x3b. These are
  visible preferred-foot inputs, not position familiarity.

The shared picker value keeps the existing role/side familiarity and key
attribute average, then multiplies a scored value by a foot percentage.
Only L/LC and RC/R lanes apply it. Equal feet, neutral centre, GK, substitute
masks without lanes, and invalid/unknown feet are neutral. For the wrong side,
subtract ceil(25 * (strong foot - used foot) / 19) percent, at most 25%.
This is a Gold design choice, not a reverse-engineered native formula.

This gives left-footed DCs/MCs the left central slot without treating it as a
wide role. It permits significant quality shortages to outweigh foot choice.
The exact Hungarian assignment still allocates the whole XI jointly; no
post-selection swap can steal a specialist from another needed position.
Availability, positional-fit threshold, fit/Under-21 priority and empty-slot
rules remain ahead of scoring. Hidden/unscored values remain unscored.
The displayed score includes the foot adjustment; fit stays positional fit.

Rosa picker_pick, Tactics picker_pick_formation and Best XI
(best_xi.c picker_compute_view with chosen tactic masks) share this calculation.
No changes to saved tactics, player attributes or saved games.

Targeted ASan/UBSan tests: all outfield roles, both central lanes and wings,
reversed slot order, neutral centre, GK/subs, equal and unknown feet, hidden
scores, weak alternatives and a short roster. Existing dynamic-roster, exact
assignment and allocation/unwind checks continue to pass.
