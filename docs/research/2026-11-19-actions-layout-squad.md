# Actions menu layout and isolated Assistant squads (Gold 2.11)

Native 3.9.68 verified with Image SHA check and Capstone before relying on APIs:

- Area popup positioning 0x403760..0x403a61, called by open 0x402d10 at
  0x402d22: thiscall (int *x, int *y), ret 8. Owner is Area+0x20e;
  owner Widget raw+0x7a identifies its parent Area. Raw widgets are 0x18c
  bytes and Areas 0xbf1. The 0x130 child branch chooses downward placement
  (0x403905..0x40394a), explaining the unreadable vertical nesting.
- 0x403200..0x4032dd sorts Area's widget indices (+0x212, count +0xb74)
  by raw Widget+0x24, its local row key. 0x5ee319..0x5ee36d appends popup
  rows, updating Area+0xbac and height; 0x5ee3a4..0x5ee443 initializes text
  and coordinate caches. Replacing only the old text bypasses those caches.
- Native Move to first/reserves is ID 3 (0x8716e5). Free release text at
  0x87207d uses 0xa8551c and its native item is ID 9 at 0x872160. Reordering
  uses these IDs, not English/Italian text matching.
- Native squad getter 0x4cc130, thiscall contract manager [0xae1050],
  (person, club), ret 8. 0x4cc2a7..0x4cc2b8 converts contract +0x35 bit
  0x40 to AL 1/2; fallback staff +0x5e is at 0x4cc2bb. This is the same
  senior/reserve mapping used by club_teams_ui.c and youth_runtime.c.

Menu policy: native Move row removed; fresh native "Squadre" submenu inserted
first, number submenu immediately before native ID 9 (or near the end when
release is absent), optional role editor last. Original native commands keep
their IDs, data and relative order. Each existing widget row key agrees with
the reordered Area list. On full menus remove only blank separators to reserve
rows, preserving the native 30-row constraint. Submenus attach directly to the
root, rather than hiding everything inside a squad/number/role group.

The positioning wrapper first calls the original, preserving its return/CPU.
Only descendants of the live profile Actions root on the same node/display
are moved beside the parent's left edge and aligned with the owner row. Clamp
at the left/top/bottom screen boundary; never switch to downward placement.
Visibility, hit testing, scrolling and native popup links stay native. Leaving
the profile clears the scope. All descendant levels and native child menus use
the same rule; other screens retain original positioning.

Picker: explicit Gold assignment takes precedence, including birthday category
promotion. Unassigned senior/reserve records use the native getter. Under squads
require explicit membership. Thus first, reserve and each Under category remain
isolated for all three pick modes, Best XI, bench and depth. In a short squad
leave positions empty, not borrowed. A valid empty computation clears the old
selection; an allocation/compute failure (no valid slots) leaves it untouched.
Virtual records are excluded before native status lookup.

Targeted ASan/UBSan tests: menu order, replacement rather than duplicate Move,
full native menus, role On/Off, original return/handlers, left positioning;
mixed native/Gold squads, senior/reserve/Under isolation, all pick kinds, bench,
short and empty selections, previous exact assignment/foot/role regressions;
release update screen. Native runtime UI smoke checks root and descendants.
