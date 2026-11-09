# Native youth schedules and staff work pages

The original Under club frame already runs native club/tactics/training callbacks
under a scoped category. Calendar/table content still created one area per row,
with 24-pixel spacing and twelve-row paging. Staff work pages similarly laid out
independent 27-pixel rows and used inconsistent fonts and club colours.

`native_list.h` now shares native Display 0x55fba0 grids, original grey widget
headers and ScreenManager 0x804100/0x8040a0 cells. One grid with twenty visible
rows lets the original area/widget machinery build and operate its scrollbar.
Column weights and content row numbers belong to the native area rather than
independently positioned row boxes. No new scroll event implementation.

Youth fixtures show the selected club's opponent, venue and own-club-first score.
Table/fixture views retain eligibility/manual-play validation and stored results.
Native bottom menu occupies 510..545: the season/status line is now at 484,
not on top of Tactics. Club-name lookups request the main club name (team 0),
removing incorrect Reserves suffixes in youth opponents and the table. Youth
heading constructs the category label from this name too. The scoped roster
context and original navigation do not change.

Scout rows cover the entire current staff count; native person links delegate to
the original game input and assignments still open scout_assignment_open. Coach
rows retain the same absolute indices/masks and per-person squad menus. Limit
one coaching grid to 48 entries to keep the original fixed widget pool safe:
seven cells plus up to six squad popup entries per coach, with the shared frame.
Subsequent groups remain accessible through the pager. Staff pages open with
team 0 so the main heading is the club rather than its reserves.

Validation:
- Native calendar test now requires all sixteen fixtures in its fixture world
  even when a legacy nonzero page is restored; checks row count/scroll-area
  bounds, filtering, rollover, disabled categories and callback unwind.
- Youth screen test supplies a misleading original "Milan Reserves" heading
  and asserts the scoped header remains "Milan - Under 18/14".
- youth_club_screen, youth_leagues_ui, manager_teams and expanded_scouts passed.
- Linux/Windows host rebuilt; Windows PE/version/icon/import/installer checks pass.
- Native 800x600 new-game UI walkthrough: coach/scout work lists; Under calendar
  and standings. Held original scrollbar down arrow advances the fixture list
  from August 2001 into February 2002; screenshots show the fixed native header
  and bottom navigation remaining unobscured. Test output remains in work/native-ui.
- Additional native UI actions: first coach fitness assignment toggles Yes to
  disabled; clicking Pat Rice opens the original staff profile; first scout
  assignment opens original Scout #1 with Steve Rowley as owner.

Interactive Windows installation and a widescreen visual pass are not verified.
