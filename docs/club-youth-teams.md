# Club-owned youth squads: implementation in progress

This is not yet a complete playable youth competition system. National youth league groups, calendars and an experimental original-engine dispatcher now exist. The complete competition lifecycle and in-game validation remain unfinished.

## Squad membership and menus

Each playing club has First team, Reserves, Under 20, Under 18, Under 16 and Under 14. Assistant → Club teams, also available as the fourth Team views tab, lists each category with original player-profile links and move menus. Only the managed club permits assignments. Players are not fabricated to fill empty squads.

Age limits are strict: <20, <18, <16 and <14. An explicitly assigned player who ages out is displayed in the next eligible older category, eventually Reserves. First team and Reserves have no age cap. Existing players retain their original first/reserve membership until assigned. Parent and borrowing clubs retain separate assignments.

Explicit assignments filter the original squad query and Gold Edition's picker, including clubs with 50 or fewer players. Under contexts exclude unassigned players as well as players assigned to other categories. Availability, status and position filters still run.

## Original squad commands

Internal moves clear the player from both original selection banks, their pending undo state, and all four youth selection/role records. Moves to First team or Reserves invoke the original move command `0x4cbd20` when the original status needs changing, then verify it through `0x4cc130`. The same original command is wrapped so profile-based promotions/demotions update an existing explicit assignment.

This is a bridge to that original command, not a claim that every contract, release, loan, holiday or linked B-club path has been exercised. Country-specific B-club moves that physically change the club still need in-game validation.

## Independent youth tactics

The youth Tactics subview provides twenty selection slots, preset formations, Gold Edition's Auto pick, captain, five pairs of set-piece takers, two playmakers, eleven shootout places, Clear and Undo. Names use the original player font and profile widgets. First/reserve tactics continue through the original screen. Full pitch editing, team/player instructions and tactic file commands are not connected to the new youth editor yet.

Each youth category owns a separate 145-byte selection/role record and an optional 6,371-byte tactic block. Native wrappers route the original selection APIs (`0x8968f0`–`0x8984d0`) to those records under an explicit youth context or native youth category. Normal original bank 0/1 calls delegate to the original implementation. `0x5fbd00` redirects a human manager's current tactic only while that manager's club has an active youth context. Two guest working blocks keep home and away tactics separate. Their contents are copied back when the context ends.

The working selection is checked against the real roster, staff table, player record, assignment and age on reads/writes. Moving a player removes him from all old youth selections and undo copies. No youth record contains host pointers. Undo is transient.

## National youth groups and calendars

Each real playing club is registered once in a national group. Groups contain at most 16 parent clubs; the last groups are balanced (17 clubs become 9+8). The same entrants have four independent competitions, U20/U18/U16/U14. National teams are excluded. Existing senior competition records, the reserves and fixture IDs are not modified.

Club teams now has Calendar and Table views, in addition to Squad and Tactics. Calendars use a deterministic double round robin, weekly from the first Saturday in August. Odd groups have byes; no club plays itself or twice in a round. Single-club nations retain their squad/table but have no fixtures. This is a default youth format, not a recreation of each country's real youth rules.

Schedules are implicit rather than millions of separately allocated fixtures. Only entrants and completed-match results are serialized. Results for different age categories are independent. Tables use three points for a win, one for a draw, then goal difference, goals scored and club ID. The result API rejects invalid fixtures and conflicting duplicate results; it has no random/reputation result generator.

The original daily season pass (`0x5d5ae0`, documented in season_change.h) synchronizes the native youth season; July starts a new calendar and clears current-season results. Current-season state persists across reloads. Previous youth-season history is not archived yet.

**Original-engine dispatch is now implemented but not yet verified in a real game.** Due calendar fixtures have a Play action for the managed club, and the end-of-day pass attempts due matches on Saturdays. Both squads must already have eleven real eligible assigned players. Complete manual XIs are preserved; incomplete XIs are repicked within the youth category. Historical intake now assigns missing real players from the season catalogue to their age squads each July; it does not automatically redistribute existing players or guarantee eleven players for every AI youth team. Incomplete AI teams keep their fixtures pending. The dispatcher requests full simulation, rejects quick fallback and records only completed results. Late fixtures record their actual date and cannot give the same club/category two games on one day, including after reload.

Temporary legacy/extended roster views and guarded placement keep the original's initial selection and later substitutions within the approved match squads. Fixtures are not inserted into the senior fixture manager. See [youth-match-engine.md](youth-match-engine.md) for original addresses, isolation, failure behaviour and outstanding validation.

## Save format

Assignments use the versioned, checksummed `BOSYOUTH` suffix in `bosman_season.dat`. Tactics use a separate versioned, checksummed `BOSYTACT` suffix after it. Readers peel tactics, assignments and coaches in reverse order before parsing the existing season part. The league entrants, season and sparse completed results use a further `BOSYLEAG` suffix, peeled before tactics/assignments/coaches. Version 2 additionally stores actual played dates; version 1 remains readable. Old saves without these suffixes remain readable. Malformed lengths, duplicate category records, duplicate selected IDs, invalid shootout slots and checksum errors reject the load and clear stale state.

## Original evidence

- `0x4cc130`: main-contract membership also uses staff status bits; secondary/loan contract membership can use contract byte +0x35 bit 0x40. It is not safe to toggle that bit for every player. `0x4cbd20` performs the actual original move and also handles special B-club cases.
- `0x482309..0x482319`: the original roster view flag is 0 for Reserve Squad and 1 for Senior Squad. Native category IDs are 0 First, 1 Reserves, 2–5 Under categories. They must be explicitly converted.
- `0x8982b0`: the original tactics bank argument selects the club/shared record or a human manager's private record; it is not a six-category index. Youth IDs never reach that original indexer.
- `0x8968f0..0x8985b2`: original record layout is tactic s16; 20 player IDs; captain at +0x52; two playmakers at +0x56; ten set-piece IDs at +0x5e; eleven signed shootout slots at +0x86, total 0x91 bytes. Preset block size is 0x18e3 (`0x896570`, `0x896660`).
- `0x8a2db0`, labels at `0x8a3ce9..0x8a3dbe` and the role table at `0x97039c`: the first four set-piece kinds are left/right free kicks and left/right corners.
- `0x540a50` checks country-specific linked-club rules; it is not a universal reserve pointer that can be copied four times.
- `0x6b5a70` allocates a 0xf63b-byte engine and invokes `0x6b7e50`, then `0x6b7f20`. `0x6b5ce0` runs it through `0x6b98c0`, writes match stats through `0x7293f0`, and destroys it through `0x6b97a0`. Registering parent-club fixtures without adapting this lifecycle would collide with senior match state. `0x6dbb10` writes a match team's selection back through `0x8984d0`; that boundary now has youth routing, and the new dispatcher keeps that context active through destruction.

## Outstanding work

[Historical real-player intake](historical-player-intake.md) now connects the multi-archive catalogue to the original regen and contract lifecycle, with July admission from age 12, age-squad assignment and a persistent save ledger. A new game reserves its complete name/staff capacity. Original-engine Windows validation remains outstanding.

Real-game validation of the original-engine dispatcher and substitutions; complete AI youth squad population; connection to all original competition/tactical commands; complete post-match player effects, appearances/discipline, match reports and historical season rollover. Current calendars/tables, experimental dispatch, completed-result recording and July schedule rollover are implemented. No synthetic results replace original simulation.

Full Windows compilation and in-game save/load, transfer, linked B-club and match tests are also outstanding.

## Verification

- `youth_matches_test`: original-service doubles around the actual native dispatcher, temporary caches, tactics, original manual placement, roster guards, result commit/rollback, byte return ABI, late fixtures and played dates. This is not an original-engine end-to-end test.
- `roster_slots_test`: temporary match view with actual canonical storage, rejected foreign writes and unchanged complete vectors.
- `youth_leagues_test`: every double-round-robin pairing once at each venue for group sizes 1–33, odd-group byes, one appearance per round, all four categories, balanced national grouping, Gregorian/leap dates, standings, idempotent results, reset on season rollover, malformed save rejection, and 32,000 clubs with less than 200 KB for unplayed schedules.
- `youth_leagues_ui_test`: actual native UI/runtime with original widget services doubled, real table boundaries excluding national teams, name labels, calendar pagination, table pagination clamp, preservation of results within the season, July rollover, Play permissions/stale widgets and unwind preservation.


- `club_teams_test`: 36 directed moves, age boundaries, 1,000 assignments, borrowing-club separation and serialization.
- `club_teams_ui_test`: original-widget service doubles, six categories, permissions, profile links, stale rows, held-click handling and pagination above 50.
- `youth_runtime_test`: actual runtime wrappers and youth tactics UI with original service doubles; four isolated selections, roles, captain, undo, original fallback/move commands, home/away isolation, separate tactic blocks, preset and player menus, permission checks, serialization and unwind preservation.
- `roster_screen_test`: original fallback, full dynamic query, explicit membership below 50, youth context excludes unassigned players.
- `dynamic_picker_test`: existing 5,000-candidate, allocation-failure and assignment checks.
- `season_part_test`: complete save formats 2, 3 and 4 with caps/goals/coaches, 1,000 assignments and four independent tactics, bounds and exact byte roundtrip.

These are native C fixtures with AddressSanitizer/UndefinedBehaviorSanitizer, not a full game test. Callback addresses are checked against the original 3.9.68 executable and the complete translated function table.
