# Historical player intake: catalogue and plan

This is the offline catalogue and planning stage of historical player intake. It reads all season archives and prepares a dated, deduplicated list of candidates. **It does not yet insert players into the recompiled game.** Rebuilding the recompiled game with these files alone does not populate youth squads.

## Agreed behaviour

- Read every ZIP below the game's `Seasons` folder, including nested folders. The uploaded November 2007 archive is a sample, not the complete input set.
- Introduce a missing real player once, like a new youth player, at the annual **1 July** intake after he has completed **12 years**. Someone turning 12 on 2 July waits until the following July.
- Use the earliest documented club in his career. If there is no usable career history, use his current club in the earliest chronological database in which a club is available. Later database appearances do not transfer or reintroduce him.
- Use first name and surname as the principal identity. Date of birth helps resolve inconsistent data; it is not part of the stable identity ID. Conflicting identities require review.
- At intake, use Under 14 for ages 12–13, Under 16 for 14–15, Under 18 for 16–17, Under 20 for 18–19, and Reserves thereafter. The existing youth membership system handles players aging out of their assigned category; this tool does not create a second person at that point.

For example, Francesco Camarda, born 10 March 2008, is eligible on **1 July 2020**, aged 12, for Under 14. In July 2022 the same person is eligible for Under 16. His inclusion in a later database does not delay his intake until that database's year.

## Run from a source checkout

Python 3.10 or later is sufficient. Only Python's standard library is used; no additional package, GitHub Actions run or paid service is needed. Run these commands in the repository, writing the outputs to a user-writable directory rather than inside Program Files:

```bash
python tools/intake/catalog.py build --seasons "C:/Program Files/CM 01-02 Bosman Edition/game/Seasons" --output historical-intake.sqlite
python tools/intake/catalog.py inspect --catalog historical-intake.sqlite --first Lionel --last Messi
python tools/intake/catalog.py plan --catalog historical-intake.sqlite --existing "C:/Program Files/CM 01-02 Bosman Edition/game/Data" --on 2001-07-01 --output historical-intake-plan.csv
```

`build` produces the SQLite catalogue and `historical-intake.sqlite.report.json`. It streams one database at a time into SQLite, rather than retaining all archives in memory. Archives and Data files are never extracted over or edited. Repacking or renaming an identical database does not create another observation.

Exit status 0 means the build has no archive/signature failures. Status 2 means a partial catalogue was produced and its report lists skipped archives or unknown signatures. Individual unresolved people remain in the catalogue with `status = review`, even when the command returns 0. Status 1 means the command failed; a failed build does not replace an earlier catalogue.

`plan` compares the catalogue with the specified Data folder, resolves club names and nations to that database's club IDs, and writes a UTF-8 CSV. This is an offline approximation: Data can include people that the selected game's database trim did not load. It does not inspect a running game or a saved game's current transfers, retirements or staff slots.

On 1 July, eligible candidates with an unambiguous club mapping have `status = due`. Other dates use `waiting_july`; younger players use `not_due`. The `intake_on` column identifies the next possible intake. Re-running planning has no effect on the game and does not mark anyone imported.

An optional `--ledger per-game-intake.json` accepts a mapping from stable identity IDs to live staff IDs, for review against an externally verified import ledger. The planner only reads it. It is not a save-format implementation, and users should not create ledger entries merely because a CSV was generated.

## Dates, chronology and identity

The catalogue recognizes databases by the pair of SHA-256 signatures of `club.dat` and `staff.dat`, using `src/recomp_rt/win/seasons_table.c`. Renaming a ZIP cannot change its chronology or date correction. The registry's database name supplies month ordering; a February update follows the preceding November update even if both belong to the same football season.

Birth and career year corrections come from `season_dates_table.c`. The career correction honours the per-person bitmap of years that Bosman deliberately left unchanged. The DOB's leap-calendar flag determines the month and day, independently of the stored year. A corrected 29 February is clipped to 28 February if the corrected year is not a leap year. The raw staff age field is not trusted.

For the uploaded November 2007 database, Lionel Messi's raw birth year is 1981. The authoritative correction is +6, yielding **24 June 1987**, rather than 1985. He is eligible from 1 July 1999; if missing at the July 2001 intake, he is 14 and the plan assigns him to Barcelona's Under 16. His first recorded career season is evidence of the club, not a lower bound on his intake year.

Unknown database signatures are still indexed, with their signature and raw observations retained, but their chronology and birth-year offset are not guessed from the ZIP filename. They cannot alone make an automatically eligible person. A missing birth day uses a conservative latest possible birthday for admission, and the oldest possible age for a squad age limit. Missing or conflicting birth years require review.

Name matching ignores case, accents, punctuation and spacing. It preserves the original display names. Two people with the same normalized full name in a single database are treated as homonyms requiring review. Across archives, conflicting exact birth dates require strong agreement before being accepted; inconsistent year-only evidence also requires review. A full-name identity ID stays stable when a later archive corrects a birth date. This cannot prove that two same-named people who never appear together are the same individual; their retained observations remain available for review.

The earliest documented career year takes precedence over current-club observations. Contradictory clubs for that earliest career year are not resolved by silently picking one. If career history is absent, the current-club fallback is explicitly labelled `current_club_fallback` and `club_evidence` retains its basis. Mapping to the destination database also requires a unique club name/alias and nation; foreign database row IDs are never treated as destination IDs.

The catalogue retains every valid observation's archive, staff ID, player ID, corrected and raw DOB, career-club evidence, and original 70-byte player record. The player payload source is the earliest chronological observation, rather than the most developed later version. These bytes are research input, not an age-adjusted youth record ready to copy into live memory. Missing names or invalid foreign rows are recorded as issues rather than fabricated.

## Original evidence and runtime work remaining

The on-disk layouts are shared with the hand port's `include/database.h`, `src/cm3/database.c` and `database_links.c`: index entries are 67 bytes after the 8-byte header, staff formats 1/2 use 157/110 bytes, player records 70 bytes, names 60 bytes, clubs 581 bytes, nations 290 bytes and staff history 17 bytes. The catalogue handles both staff formats. Existing Bosman season/date metadata is reused rather than replaced by a separate list of year offsets.

The original's relevant regen code was inspected at these addresses:

- `0x7a65d0`, specifically `0x7a65f6..0x7a6654`, checks a due staff queue and a nonempty player-data pool, resolves a live staff slot and calls `0x7abac0`.
- `0x7abac0` checks the staff's runtime state flags and absence of a club (`0x7abad2..0x7abaf1`), consumes the first pool entry (`0x7abb0e..0x7abb1a`) and attaches a real player-table record (`0x7abb1f..0x7abb38`). It is not a general-purpose allocator for arbitrary future database records.
- `0x7abd75..0x7abd99` chooses names through the original's nation-specific name services. `0x7ace9b..0x7acf16` performs club-placement/contract-related calls; `0x7acf9a..0x7acfa6` updates the person's name indexes.

Still required before historical players can appear in a playable game:

1. Load the catalogue through a portable runtime input and resolve people/clubs against the **loaded world**, not only the Data files.
2. Reserve or safely reuse staff, player, preference and name records; initialize original runtime state and contracts through the appropriate lifecycle. Future database IDs and pointers cannot be copied into the running world's tables.
3. Prepare age-appropriate player data without copying a later adult's current ability and reputation into a twelve-year-old unchanged.
4. Connect a 1 July intake pass and new-game catch-up to club membership and Under assignments, then record each successful identity in that game's versioned save data. Failed imports must remain retryable, and reloads must not duplicate a person.
5. Validate original search/name indexes, training, tactics, roster counts, transfers, retirement/regen interactions, and save/load with real original-engine games.

No native regen hook, live insertion, automatic AI youth filling, save ledger or setup change is included in this stage.

## Verification

```bash
python -I tests/intake/test_catalog.py -v
```

The tests cover multiple chronological sources, duplicate ZIPs, renamed archives, both staff formats, career-year exceptions, first-career precedence and current-club fallback, transfers without reinsertion, homonyms, conflicting dates, year-only dates, July cutoffs, Camarda's U14/U16 ages, existing people and ledger suppression, bad table references, unsafe ZIP paths, unknown signatures and preservation of an existing catalogue after a failed build. CTest registers this as `historical_player_intake` using the configured `RECOMP_PYTHON`.

Set `CM0102_INTAKE_SAMPLE_ZIP` to the uploaded November 2007 archive to enable an additional real-format check of its signature, table count and Messi record. The archive and its player records are not committed to the repository.
