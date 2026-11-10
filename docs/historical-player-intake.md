# Historical real-player intake

Historical intake is connected to the recompiled game. A new game or a save without intake progress starts a 30-batch backfill, processing one stable slice per game day and resuming its global cursor after save/load. Later checks run in June and from 15 December through 15 January; a newly eligible player can also enter on the exact twelfth birthday. Each player is admitted at most once through the per-save identity ledger; no per-player entry date is stored. New intake players receive a two-year contract from the intake date.

Each run appends a CSV diagnostic section to `historical-intake.log` in the configured save folder. It records inserted players and skipped candidates with the identity, names, birth date, club/nation and a specific reason (for example, under 12, ambiguous existing name, missing club mapping, or failed native contract placement). Logging errors are reported to the normal runtime log.

## Rules

Use **Importa giocatori** on Setup Game and select one or more ZIPs. Repeat for any other season archives, not only the uploaded November 2007 sample. The initial backfill includes missing players already aged 12 or older, spread across 30 daily batches. Later, a player who reaches age 12 enters on that birthday; unresolved older candidates are retried during the scheduled half-year checks. His first documented career club has precedence. Without usable career history, use the current club of the earliest chronological observation with a club. Later archives neither transfer nor recreate the player.

Ages 12–13 enter Under 14, 14–15 Under 16, 16–17 Under 18, 18–19 Under 20, and older players Reserves. Existing explicit youth assignments promote through their categories as the player ages. Francesco Camarda, born 10 March 2008, enters on his twelfth birthday in 2020 in Under 14 and is eligible for Under 16 in 2022. Someone born on 2 July enters on 2 July when he turns 12.

The importer matches first name and surname against the loaded world's staff, including nonplayers. Existing people retain their club, player data and squad; they are acknowledged in the ledger. Ambiguous names, dates, clubs or nationalities are left unresolved. The importer never picks a random alternative club for a missing mapping. Unresolved entries can be retried in later June and December–January batches.

## Manual import and persistent database

On Setup Game click **Importa giocatori**, then **Seleziona ZIP**. Select several archives together with Ctrl/Shift. Import runs on a worker while its screen remains responsive; wait for the result before starting a new game. The same archive is skipped on subsequent imports. Different archives merge into the existing catalogue regardless of selection order. The original Data files and existing careers are not rewritten.

The installed game parses the ZIPs natively; Python, SQLite and external tools are not required. The user folder contains `PlayerImports/current`, a generation catalogue, and its checked `players-*.bin` runtime database. The manifest is replaced only after both generation files have been written and synchronized. Failed imports leave the previous generation available. No ZIP is opened by the ordinary historical-intake load path. The legacy `game/Seasons/historical-intake.bin` is ignored unless explicitly selected with the developer override.

Imports take full effect in new games. If Start New Game previously loaded a database and the player backed out, the next start discards those retained tables and loads the imported generation with matching names and capacity. No live career is rebased or save file rewritten. A saved career retains its existing identities and previously allocated capacity; subsequent historical intake can use only names and unused staff capacity already present in that world. Import is not a save migration.

Import also prepares persistent identification results for installed Data and already extracted databases. Size/time metadata, signature-table changes and damaged cache rows invalidate cached results. Small rules/names/club-move configuration tables still load once per process. Competition additions, language row fitting, dates, history and division changes still apply to the chosen world: precomputing these without that world's records would produce incorrect seasons or missing translated names. Creating an extended roster now tolerates incomplete contract indices only during new-game construction, caches the derived membership, and rebuilds against completed contracts afterwards.

Under-12 people from imported archives remain catalogue records until their twelfth birthday. Guards also hide under-12 player records already contained in an original database or older save from squad lists, searches, profiles and selection, using their actual birthday. See [minimum-player-age.md](minimum-player-age.md).

Build/update, from an authenticated MSYS2 MINGW64 checkout:

```bash
cd /c/bosman-build-nuovo
git switch main
git pull --ff-only origin main
cmake -S . -B build-win \
  -DCMAKE_TOOLCHAIN_FILE=packaging/windows/mingw-w64-x86_64.cmake \
  -DSDL2_DIR=<SDL2-devel-2.x-mingw>/x86_64-w64-mingw32/lib/cmake/SDL2 \
  -DCM0102_EXE=<clean-game-files>/cm0102.exe \
  -DCM0102_INTRO_LOGO_RGN=<path-to-Data/bosman_logo.rgn>
cmake --build build-win --target windows_roster_update --parallel 2
```

Create the Gold Edition PNG from the original site logo with `tools/logo/make_bosman_logo.py`, then create the RGN with `tools/release/make_intro_logo.py`; the update installer requires it and installs it into the existing game's `Data` folder. This builds `build-win/cm0102_recomp.exe` and `build-win/Gold-Rose-Attributi-2.0-Setup.exe`. It does not scan season ZIPs, even when an older CMake cache contains HISTORICAL_SEASONS_DIR. No GitHub Actions or paid service is involved. Close the game, run the update, then use Importa giocatori from the main screen.

The offline Python inspection tool remains available for developers:

```bash
python tools/intake/catalog.py prepare --seasons "C:/Program Files/CM 01-02 Bosman Edition/game/Seasons" --output build-win/Seasons/historical-intake.bin
python tools/intake/catalog.py inspect --catalog build-win/Seasons/historical-intake.sqlite --first Lionel --last Messi
```

Only explicitly invoking `historical_intake_pack` runs this optional build target. It is not a dependency of the executable or either installer, and its output is not installed automatically. `RECOMP_INTAKE_PACK=<path>` explicitly selects a developer pack; `RECOMP_HISTORICAL_INTAKE=off` disables intake. Unknown database signatures and conflicting identities are reported rather than guessed.

## Catalogue and offline planning

`build --seasons <folder> --output <catalogue.sqlite>` scans recursively, streams one database at a time into SQLite and deduplicates identical database contents even when ZIP names or compression differ. `export --catalog <catalogue.sqlite> --output <pack.bin>` exports only resolved entries with valid CP1252 names, nationality and original player data. Neither operation changes the archives or Data files.

The catalogue recognizes databases using the SHA-256 pair for club.dat and staff.dat from seasons_table.c. Chronology comes from authoritative database names rather than ZIP labels: a February update follows the preceding November update even within the same football season. Birth and career corrections reuse season_dates_table.c, including individual career-year exceptions. The date's leap-calendar flag determines month/day independently of the raw year.

For the November 2007 sample, Messi's raw 1981 birth year becomes 24 June 1987 after the authoritative +6 correction. If missing from the original database, he is included in the initial 2001 backfill and assigned to Barcelona's Under 16. The first recorded career year proves the club, not the earliest permitted intake year.

Names ignore case, accents, punctuation and spacing while retaining their display spelling. A full-name SHA-256 identity remains stable when later archives correct a birth date. Homonyms in a single archive and conflicting birth evidence require review. Different first-name spellings with the same normalized surname and exact birthday are also quarantined when one first name consists of the other's tokens (for example, an added middle name); they are not merged automatically. `catalog.py inspect` shows every source observation and its staff/player IDs, while IDs remain scoped to their source database and are not treated as cross-version identities. Missing birthday information uses the latest possible birthday for admission and the oldest possible age for category caps. Unknown database signatures are indexed without inventing year offsets. This does not prove that same-named people who never appear together are the same individual; source observations remain available for review.

An offline CSV planner is still available with `plan --catalog <catalogue.sqlite> --existing <Data-folder> --on YYYY-MM-DD --output plan.csv`. It compares the Data files rather than a live world and never inserts or acknowledges a person. The optional JSON ledger argument is only for offline review; the actual game ledger is embedded in the save.

## Storage and original lifecycle

The loader adds canonical first, last and common names through the same virtual-file layer as season club records, before original table allocation and pointer resolution. Existing row IDs remain unchanged. New manager-name blanks and manager pointers remain separate. No Data file on disk is edited and no live name pointer is rebased.

Virtual file registrations replace an existing case-insensitive path. Historical name/index overlays therefore take precedence over files already merged by the season club-record loader, without consuming duplicate registration slots. After a saved game loads, intake runs only after the extended rosters have been unfrozen and their load-time cache reset, so clubs with all first fifty slots occupied can accept the new players immediately.

The staff reserve and player spare capacity grow before allocation. Preferences are extended at the existing pre-ID-pass boundary, while references are still IDs; every dormant staff row receives its own canonical preference record before resolution and compaction. Historical blank staff are tagged and retained by the original trim, while the original fictional-player quota excludes those dormant rows. The trim's shrink allocations retain the expanded spare too. Managers remain the final sixteen active staff records. Once creation has finished, intake takes only unused blank staff and previously unoccupied player capacity; it never overwrites an existing player or uses a retired person's identity.

For initialization, a temporary one-entry player-data pool is installed on the original regen object. Only that private call suppresses random club placement and Bosman's normal nation redistribution. The original pool pointer/count/capacity and nation count are restored even during unwinding. The importer then installs the canonical identity, actual birth date and nationality, adapts attributes, and requests the exact resolved club through the original placement/contract function. A nonzero return alone is insufficient: the club link and a main contract with matching staff/club IDs are required before assignment and ledger commit. After that contract is confirmed, its staff-row end date at +0x46 is set to two calendar years after intake, using the game's eight-byte date layout. The original placement/contract path is `player_regen_sign_for_club` 0x7a6f10; `CONTRACT_MANAGER::initialise_all_staff_contracts` 0x4c7560 reads the contract end at staff +0x46/+0x48 (see [the date-shift evidence](research/2026-10-17-season-date-shifts.md#staff-contract-end)).

Current ability and reputations are scaled from 25% at age 12 to 100% at 20. Positive potential ability is retained; unknown negative potentials get a bounded initial estimate. The original attribute adaptation runs again. This is a development heuristic, not a reconstruction of each person's true childhood attributes or a promise that the simulated career matches history. No future career history or contracts are copied from later databases.

The portable pack has a 24-byte little-endian header: BOSINPK1, version 1, record count, fixed row size 432 and payload CRC32. Each row has identity32, six CP1252 strings, birth year/day, year-only flag and the source 70-byte player record. Corrupt, duplicate or unsorted identities, invalid dates, oversized counts and malformed strings reject the whole pack before world mutation.

The versioned BOSINTAK suffix of bosman_season.dat stores sorted identity32/staff-ID pairs with length and checksum. It is peeled before the existing league/tactics/assignment suffixes. Empty/legacy saves need no new suffix. A damaged ledger rejects the load and clears stale state. Reserving host ledger/assignment capacity precedes world changes. A cleanly rejected placement restores the unused staff/player records; a partially created contract is retained for diagnosis instead of being destroyed with unverified cleanup. No identity is acknowledged merely for planning or an unsuccessful call.

## Original evidence

Original 3.9.68 code was inspected at these addresses:

- 0x528540, allocation sites 0x529b39/42, 0x529bfe and 0x52a04b: expanded staff/player spares and matching subtraction from active counts.
- 0x529f07..0x529f37 and 0x52a9d3: contiguous canonical name allocation and separate manager name rows.
- 0x524d70, especially 0x525331, 0x525f84, 0x525fdd/ff0 and 0x526010: staff compaction, fictional-player quota and shrink allocations. The checked translation preserves tagged dormant rows and capacity together.
- 0x7a65d0 at 0x7a65f6..0x7a6654: the normal due-staff queue checks its real player-data pool before regeneration.
- 0x7abac0 at 0x7abad2..0x7abaf1 and 0x7abb0e..0x7abb38: runtime eligibility flags, no existing club, pool consumption and attachment of a canonical player-table record.
- 0x7abd75..0x7abd99: nation-specific random name services. The importer replaces these with preallocated canonical names after initialization.
- 0x538ec0 and 0x538bc0: attribute adaptation, not name-index registration. Earlier research text incorrectly described these calls as name indexing.
- 0x7a6f10: free-slot walk at 0x7a6f32..0x7a6f6a now uses the full roster; original contract creation at 0x7a7078 and lookup at 0x7a70d6 remain. This path independently had a fixed 50-player bound.
- 0x4cf5a0: canonical main-contract lookup through the staff runtime row.

## Verification

The native ZIP-import API is tested with all 24 selection orders of four original-format databases, incremental sessions, earliest-current-club fallback, career precedence, homonyms, missing/uncertain birthdays, conflicting identities and whole-batch rollback. The uploaded November 2007 ZIP exports 105,625 usable records; its native pack is byte-for-byte identical to the offline Python export. Import-screen tests cover cancellation, background-worker failures/completion, original-widget text capacity, preflight, reload and long reports. Actual retained-database wrappers are tested with season code on and off. The installed-Data signature cache is tested for reuse and invalidation.

Python tests cover multiple archives, duplicate contents, both staff formats, date/career corrections, first-club fallback, July admission, identity ambiguity, malformed tables and stable CRC-protected export. The optional CM0102_INTAKE_SAMPLE_ZIP check reads the uploaded real-format November 2007 archive.

Native tests exercise the actual importer with original services doubled: successful mutations, canonical names, exact-club placement, age-scaled data, Under 14 assignment and promotion, existing-person suppression, late birthdays, new-game catch-up, failed-placement rollback, normal callback fallback and return ABI, unwind pool restoration, damaged pack rejection and ledger reload. Separate tests cover pre-resolution preference growth, name overlays/manager pointers and 10,000 ledger identities with malformed suffixes. Complete season-part tests cover save forms 2/3/4, byte-exact roundtrip, youth assignments and corrupt-ledger rejection. AddressSanitizer and UndefinedBehaviorSanitizer checks pass.

The review regressions link the actual file layer and saved-game wrapper. `historical_memory_files` reads the updated index and historical names over preexisting season overlays, including replacement at the 32-slot limit, existing handles, case variations and unchanged disk files. `historical_load_order` and its season-code-off variant load a club with all fifty fixed slots occupied and add its 51st player through real extended-roster storage; failed loads and unwinding skip intake and retain the original CPU result. Both regressions fail against the pre-fix implementations and pass with ASan/UBSan after the fixes.

The full 11,747-function translation validates all added instruction sites and callbacks against the original. Modified generated shards and native integration sources pass C syntax checks. These checks do not replace an original-engine Windows play-through, which remains outstanding, including first intake, original search, training, transfers and repeated save/load.

## Intake isolation and missing sides (November 2026)

The scheduled intake now snapshots the current player records and the personality
bytes of staff before calling any insertion services, and restores the records
of people already present when the batch finishes, including a failed batch or
an unwind. This is a snapshot of live simulation values, not the selected Data
files or the values at game creation: development between consecutive intakes
remains intact. Appended players retain their initialization, contracts,
statistics, team assignment and ledger entries. A changed existing player ID
is treated as an invariant failure rather than silently repaired. This is a
defensive boundary; it does not establish which native service caused a change
reported in a user's save.

Player position bytes +0x17, +0x18 and +0x19 are right, left and centre. When
all three are absent from the catalogue, attribute preparation retains the
sides resolved by the native regeneration call, instead of copying three zeros
back over them. Explicit catalogue sides, including their zero alternatives,
remain unchanged. No side is invented if both the source and native result
omit it. Original code inspected: the new-game initializer adjusts positional
bytes at 0x538604..0x5386fa; regeneration finishes its per-person normalization
with 0x538ec0/0x538bc0 at 0x7acf9b/0x7acfa1. These are per-person calls; this
change does not rerun initialization over the existing player table.

Regression verification includes a native-service double that deliberately
changes an existing player's ability, relative skill and personality during
both failed and successful insertions, and checks that later development is
preserved at the next annual intake. These tests do not reproduce a particular
user's July 2001 errors. Those still require the error text/log and preferably
a save immediately before intake. The four screenshots referenced by an old
pasted conversation are not included in this checkout; visual parity of the
Under and staff pages remains pending their availability.

The callback registry now includes the pre-existing call to 0x7c5d80, verified
against its original eight-byte signature. Its implementation reads the player
ID at 0x7c5dc9, selects a statistics category at 0x7c5dd6..0x7c5e09 and allocates
or returns the 32-byte category record at 0x7c5e3d..0x7c5f59. The full function
returns with `ret 8`; the caller supplies the player record and category 6.
This registry entry makes clean recompilation validate that intake service.
