# Gold role editor and pitch lines

Native 3.9.68 checked with tools/recomp/pe.py and Capstone:

- 0x5b7d20..0x5b7de2 reads player role bytes +0x0f..+0x15,
  choosing natural ratings at 15 and then a lower threshold. Existing picker
  inventory documents +0x16 wingback and +0x17/right, +0x18/left, +0x19/centre.
  Role/side ratings are independent axes; changing right to zero would remove
  M(R) as well as D(R). A Cartesian native mask cannot express D(C)+M(R)
  without also implying D(R).
- 0x53ee50 starts by reading buffer arg1 and data arg0; 0x89d01f..0x89d031
  calls it as (player data, buffer, 2000, 1), cdecl. The wrapper preserves the
  original CPU/return and replaces only text for edited identities.
- 0x6e2f20..0x6e3090: staff arg0, player data arg1, position mask arg3.
  An explicitly excluded role/lane scores -10000, the native invalid-candidate
  result (0x6e2f61..0x6e2f6f). Generic/no-role scoring is delegated untouched.
- 0x5b81d0..0x5b820c maps L/LC/C/RC/R to lane indices 0..4, as verified for
  2.09. No parsing of position captions or assumptions about slot order.

Gold exclusions use 8 x 5 bits: GK, SW, D, DM, M, AM, F, WB and the five lanes.
The menu permits whole roles, independent lanes across every role, or one
specific pair; restore clears that player's exclusions. At least one role/lane
with native familiarity >=10 must remain. Changes never rewrite native role
ratings or any attributes. Native position summary and native selection scoring
honour edits, as do Gold's picker, bench/depth and Best XI. An entirely removed
candidate position cannot be filled even as an emergency by the Gold picker;
wingback fallback cannot reintroduce the removed D/DM position. Native manual
out-of-position placement remains a normal game action.

Settings switch defaults Off and gates menu build and input; editing is offered
only for managed clubs. It is an editing permission, not a temporary ability
modifier: saved exclusions still apply with the switch Off. Restore is explicit.
Menu uses native nested popup builders, reusing the existing squad submenu so
that a full 30-item native Actions area is not overflowed.

Exclusions are inside the optional season save part, after the current tails:
GOLDROLE footer, version 1, bounded count, sorted unique staff IDs, first/surname/
common name IDs and birth identity, 40-bit mask, explicit size and FNV checksum.
No external sidecar or user database edit. Malformed rows/checksums are rejected;
read commits only a fully validated array. Full season-part reset clears state;
older saves without a tail load unedited. Regenerated/reused IDs with another
identity never inherit edits. The existing guarded season-part writer includes
these bytes, including base-2001 careers. Turning Off does not erase the tail.
Save normally after edits; use 2.10 or later to retain the extension.

Horizontal lines already correspond to seven distinct mask bits in picker.c:
GK -> SW -> D -> DM -> M -> AM -> F. Best XI place() already draws seven rows.
Added a regression with reversed slot order and a specialist for each line;
assignment follows the mask, not the role caption or slot order. AM and F are
separate; no unsupported extra PC/AC engine type is fabricated.

Targeted tests: role_editor (core, native wrappers, independent axes/exact pairs,
restore, last-valid guard, identity and checked tail), dynamic_picker (all seven
lines, exclusions including WB fallback, previous foot/lane and assignment cases),
player_actions (Off/On, command widgets and dispatch), season_part (roundtrip
alongside regen/hidden/caps/etc) and updates_screen, with ASan/UBSan.
