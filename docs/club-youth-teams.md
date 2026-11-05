# Club-owned youth squads: implementation in progress

This branch is **not the complete youth competition feature**. Do not describe it as four playable youth leagues or a complete replacement for the reserves system.

## Implemented

- Each playing club has six named squad categories: First team, Reserves, Under 20, Under 18, Under 16 and Under 14. The four youth categories exist even when empty; no player or database row is fabricated to fill them.
- Assistant → Club teams opens the manager. It is also the fourth tab in Team views. Other clubs can be viewed; only the managed club permits assignments.
- Each row links to the existing player profile, shows age and offers Move to with the eligible destinations. A player belongs to one explicit category for each parent club. Parent and borrowing club assignments remain separate. The employment/loan contract and club ownership are not changed.
- Under 20 means age <20, Under 18 <18, Under 16 <16 and Under 14 <14. A player who ages out is displayed in the next eligible older category, eventually Reserves at age 20. First team and Reserves have no age cap. Existing players are not automatically taken from their current first/reserve squad.
- Explicit assignments affect the original first/reserve roster query, even for a club with 50 or fewer players. They also filter Bosman’s picker/Best XI candidate lists. Existing status, position, sorting and availability logic remains in the roster query.
- Assignments persist in a versioned, checksummed BOSYOUTH suffix after the existing coach suffix in bosman_season.dat. Existing saves without the suffix remain readable; bad suffixes stop the load and clear stale state.

## Original evidence and boundaries

The contract-based first/reserve status reader `0x4cc130`, especially `0x4cc285..0x4cc2b8`, reads contract byte +0x35 bit 0x40 and returns the existing binary status. The original squad query `0x4841d0` checks that status (`0x4cc130`) alongside team index 0/1. The existing dynamic query in roster_screen.c already reproduces those filters and allows the extension to supersede only the binary membership test for explicitly assigned players.

`0x540a50` is **not a universal reserve-team pointer**: its code at `0x540aca..0x540b1a` checks the club's nation and special linked-club rules. Cloning that pointer four times would not create valid youth teams for all countries. The new categories therefore share the real parent club and player identities, while keeping independent category membership outside the original binary arrays. Codes 2–5 are never passed into the original two-team tactics arrays.

The menu uses the existing Assistant popup and the Team views screen-stack integration (original `0x7fe600`, `0x7ff010`, `0x7ff270`), and creates the original area, cell and popup widgets. Native callback sites are registered and checked against original executable bytes.

## Still required before this feature is ready

- Bridge membership changes to **all** original first/reserve commands and selection/tactics containers, not only the roster view and Bosman picker. In particular, existing original selections are not yet cleared on an internal move, and old profile commands may disagree with the extended assignment.
- Independent selections, tactics and captain for each youth squad.
- Youth competition registration, dedicated leagues, calendars, fixture dispatch, age validation on match day, results, tables and season rollover. No synthetic match results or placeholder leagues have been added.
- Integration with the original reserve match engine without sharing or overwriting the first/reserve match state.
- Full Windows build, visual menu verification and in-game save/load/transfer/match tests.

## Verification

`club_teams_test` checks all 36 directed moves among six squads, age boundaries and promotion, 1,000 assignments, club/loan separation, checksums and serialization.

`club_teams_ui_test` runs the UI code with engine services doubled: menu destinations, profile rows, permissions, stale cache rejection, underage eligibility, held-click protection and pagination above 50.

`roster_screen_test` additionally checks that explicit assignments bypass the <=50 fallback and affect first/reserve lists. `dynamic_picker_test` still passes its existing 5,000-candidate checks. `season_part_test` adds 1,000 youth assignments alongside caps, goals and coach assignments for formats 2, 3 and 4, with byte bounds, exact roundtrip and corrupt-footer rejection. These fixtures use AddressSanitizer and UndefinedBehaviorSanitizer; they are not a full game test.
