# Historical real-player intake

Historical intake is connected to the recompiled game. At each 1 July it creates missing real players from the season-archive catalogue, uses the original regen initialization and club/contract placement, and assigns the player to the parent's age squad. A per-save identity ledger prevents reinsertion after reload, retirement or staff-slot recycling. This is experimental runtime integration: the native tests and complete translation pass, but a Windows game has not yet been played through an intake.

## Rules

Read every ZIP under the selected Seasons folder, not only the uploaded November 2007 sample. A missing player enters once on 1 July after completing 12 years. His first documented career club has precedence. Without usable career history, use the current club of the earliest chronological observation with a club. Later archives neither transfer nor recreate the player.

Ages 12–13 enter Under 14, 14–15 Under 16, 16–17 Under 18, 18–19 Under 20, and older players Reserves. Existing explicit youth assignments promote through their categories as the player ages. Francesco Camarda, born 10 March 2008, first enters on 1 July 2020 in Under 14 and is eligible for Under 16 in 2022. Someone born on 2 July waits until the next July. A new game starting after July catches up using age on that year's 1 July; loading a game on another date waits for the next July.

The importer matches first name and surname against the loaded world's staff, including nonplayers. Existing people retain their club, player data and squad; they are acknowledged in the ledger. Ambiguous names, dates, clubs or nationalities are left unresolved. The importer never picks a random alternative club for a missing mapping. Unresolved entries can be retried at later July intakes.

## Build and Windows update

The installed game reads a portable player pack; it does not need Python or SQLite. During compilation Python 3.10+ scans all local season ZIPs, builds the SQLite catalogue and exports `build-win/Seasons/historical-intake.bin`. Python uses only its standard library for this work. No GitHub Actions or paid service is required.

CMake discovers Seasons beside CM0102_GAME_DIR, beside the original program, in the source folder, or in the existing Windows installation. It can also be set explicitly. In an already configured MSYS2 MINGW64 source checkout:

```bash
cd /c/bosman-build-nuovo
cmake -S . -B build-win -DHISTORICAL_SEASONS_DIR="C:/Program Files/CM 01-02 Bosman Edition/game/Seasons"
cmake --build build-win --target windows_roster_update --parallel 2
```

The second command builds the recompiled game, prepares its player pack and creates `build-win/Bosman-Roster-Update.exe`. That update backs up the installed program and installs both the program and `game/Seasons/historical-intake.bin`. It does not replace the existing database ZIPs or Data files. Native Windows paths are converted before invoking makensis, including paths containing spaces. `windows_installer` also includes the pack when its generation target is configured.

**Start a new game for the complete catalogue capacity and canonical names.** Existing saves remain readable, retain any previously imported identities, and can use already available names and blank rows. They cannot acquire all missing names or extra dormant staff rows retroactively. Adding archives with new people after a game was created can likewise require a new game for the enlarged name/staff capacity. Live tables are not rebased after pointer resolution.

Manual preparation and inspection from the checkout:

```bash
python tools/intake/catalog.py prepare --seasons "C:/Program Files/CM 01-02 Bosman Edition/game/Seasons" --output build-win/Seasons/historical-intake.bin
python tools/intake/catalog.py inspect --catalog build-win/Seasons/historical-intake.sqlite --first Lionel --last Messi
```

`prepare` writes a catalogue, reports and the pack. Reports identify unknown archive signatures, invalid rows and rejected/unresolved identities; these are not guessed into the game. The test overrides `RECOMP_INTAKE_PACK=<path>` and `RECOMP_HISTORICAL_INTAKE=off` select another pack or disable intake. The game logs inserted, existing, underage and unresolved counts for each intake; ambiguous existing names are included in unresolved and reported separately.

## Catalogue and offline planning

`build --seasons <folder> --output <catalogue.sqlite>` scans recursively, streams one database at a time into SQLite and deduplicates identical database contents even when ZIP names or compression differ. `export --catalog <catalogue.sqlite> --output <pack.bin>` exports only resolved entries with valid CP1252 names, nationality and original player data. Neither operation changes the archives or Data files.

The catalogue recognizes databases using the SHA-256 pair for club.dat and staff.dat from seasons_table.c. Chronology comes from authoritative database names rather than ZIP labels: a February update follows the preceding November update even within the same football season. Birth and career corrections reuse season_dates_table.c, including individual career-year exceptions. The date's leap-calendar flag determines month/day independently of the raw year.

For the November 2007 sample, Messi's raw 1981 birth year becomes 24 June 1987 after the authoritative +6 correction. If missing in July 2001 he enters Barcelona's Under 16. The first recorded career year proves the club, not the earliest permitted intake year.

Names ignore case, accents, punctuation and spacing while retaining their display spelling. A full-name SHA-256 identity remains stable when later archives correct a birth date. Homonyms in a single archive and conflicting birth evidence require review. Missing birthday information uses the latest possible birthday for admission and the oldest possible age for category caps. Unknown database signatures are indexed without inventing year offsets. This does not prove that same-named people who never appear together are the same individual; source observations remain available for review.

An offline CSV planner is still available with `plan --catalog <catalogue.sqlite> --existing <Data-folder> --on YYYY-MM-DD --output plan.csv`. It compares the Data files rather than a live world and never inserts or acknowledges a person. The optional JSON ledger argument is only for offline review; the actual game ledger is embedded in the save.

## Storage and original lifecycle

The loader adds canonical first, last and common names through the same virtual-file layer as season club records, before original table allocation and pointer resolution. Existing row IDs remain unchanged. New manager-name blanks and manager pointers remain separate. No Data file on disk is edited and no live name pointer is rebased.

Virtual file registrations replace an existing case-insensitive path. Historical name/index overlays therefore take precedence over files already merged by the season club-record loader, without consuming duplicate registration slots. After a saved game loads, July intake runs only after the extended rosters have been unfrozen and their load-time cache reset, so clubs with all first fifty slots occupied can accept the new players immediately.

The staff reserve and player spare capacity grow before allocation. Preferences are extended at the existing pre-ID-pass boundary, while references are still IDs; every dormant staff row receives its own canonical preference record before resolution and compaction. Historical blank staff are tagged and retained by the original trim, while the original fictional-player quota excludes those dormant rows. The trim's shrink allocations retain the expanded spare too. Managers remain the final sixteen active staff records. Once creation has finished, intake takes only unused blank staff and previously unoccupied player capacity; it never overwrites an existing player or uses a retired person's identity.

For initialization, a temporary one-entry player-data pool is installed on the original regen object. Only that private call suppresses random club placement and Bosman's normal nation redistribution. The original pool pointer/count/capacity and nation count are restored even during unwinding. The importer then installs the canonical identity, actual birth date and nationality, adapts attributes, and requests the exact resolved club through the original placement/contract function. A nonzero return alone is insufficient: the club link and a main contract with matching staff/club IDs are required before assignment and ledger commit.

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

Python tests cover multiple archives, duplicate contents, both staff formats, date/career corrections, first-club fallback, July admission, identity ambiguity, malformed tables and stable CRC-protected export. The optional CM0102_INTAKE_SAMPLE_ZIP check reads the uploaded real-format November 2007 archive.

Native tests exercise the actual importer with original services doubled: successful mutations, canonical names, exact-club placement, age-scaled data, Under 14 assignment and promotion, existing-person suppression, late birthdays, new-game catch-up, failed-placement rollback, normal callback fallback and return ABI, unwind pool restoration, damaged pack rejection and ledger reload. Separate tests cover pre-resolution preference growth, name overlays/manager pointers and 10,000 ledger identities with malformed suffixes. Complete season-part tests cover save forms 2/3/4, byte-exact roundtrip, youth assignments and corrupt-ledger rejection. AddressSanitizer and UndefinedBehaviorSanitizer checks pass.

The review regressions link the actual file layer and saved-game wrapper. `historical_memory_files` reads the updated index and historical names over preexisting season overlays, including replacement at the 32-slot limit, existing handles, case variations and unchanged disk files. `historical_load_order` and its season-code-off variant load a club with all fifty fixed slots occupied and add its 51st player through real extended-roster storage; failed loads and unwinding skip intake and retain the original CPU result. Both regressions fail against the pre-fix implementations and pass with ASan/UBSan after the fixes.

The full 11,747-function translation validates all added instruction sites and callbacks against the original. Modified generated shards and native integration sources pass C syntax checks. These checks do not replace an original-engine Windows play-through, which remains outstanding, including first intake, original search, training, transfers and repeated save/load.
