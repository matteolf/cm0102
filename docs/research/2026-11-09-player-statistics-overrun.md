# Appended players, statistics capacity and the August crash

The supplied split archive was reconstructed locally. Neither the private save
nor its extracted data or diagnostics are committed.

The August 20 career contains 109,007 player rows but PlayerStats has 100,249
reference rows. Each reference row is 39 bytes, independently allocated from
the 70-byte player table. The missing category-6 lookup for player ID 106,647
reproduces club_records.cpp 794 on August 22, while updating Levadia's European
Champions Cup match. Native lookup 0x7c3920 uses `manager+0x30 + player_id*39`
without checking `manager+0x34`. This ID is outside that allocation.

Historical intake previously incremented PLAYER_N and reused the original
regeneration lifecycle without growing this separate table. Regeneration
itself calls PlayerStats::reset_player at 0x7abbf9 (target 0x7c6650), so growing
only after regeneration would still permit an out-of-bounds write.

The fix grows the reference allocation before exposing an appended ID. New
rows use the original initialization from 0x7bffde..0x7c00d3: eight -1 dwords,
then seven zero bytes. Growth is in blocks of 1,024 rows to avoid copying the
whole table for each intake. Successful intake creates the missing club-total
category through native 0x7c5d80. Existing rows and category records are kept.
Loaded short tables are extended before daily processing; missing club-total
records for the appended IDs are created through the same original routine.

After that correction, the second reported error reproduced on August 23:
FILE_LLIST::add_node, file_llist.cpp 177. The debugger identifies ban_history.tmp,
20-byte payload plus a 4-byte next offset, not club cup history.tmp. Staff ID
3,804 already has head -65,536 and tail -458,753 in the supplied saved discipline
data. These are impossible file offsets. The earlier out-of-bounds statistics
accesses can affect neighboring allocations; this trace proves the short
statistics table and separately proves existing discipline corruption, without
claiming to have recovered the historical writer of every damaged byte.

A migration runs only for the legacy short-statistics-table signature. It checks
history offsets against the extracted ban-history file length/alignment and
ban slots against the native rule and used-record ranges. Empty history heads
and empty rule slots retain their native ignored/stale fields. Only impossible
references are removed; valid-looking references are retained. This is a
structural recovery, not reconstruction of lost discipline history. The original
uploaded save remains unmodified. An earlier unaffected save is preferable when
available.

A further real reload check found index.cpp 5809: ITALIAN_SERIE_A was missing
when an Italian-origin career had subsequently been saved with English names.
The season rename wrapper substituted the remembered Italian original "Serie A"
for the now-valid English "Italian Serie A". It now keeps a current name that
matches the original executable's key table if the remembered original does not.
Normal season renames continue to use their recognized original key. This uses
the existing generated key table, not a new name/index mapping.

Validation includes the runtime intake/rollback/unwind tests, a short-table
migration test with allocation canaries, preservation of existing rows and valid
ban/history references, idempotence, and tests for both translated and normal
season-name lookup. The full Windows executable was rebuilt. The supplied career
advanced from August 20 through August 25 and saved with result 1 without either
reported error. The repaired save reloaded successfully and advanced another 17 days, through
September 11, saving again with result 1. With the marker-less legacy fix, the
September 8 retirement scan completed in 0.302 seconds (the preceding build
took 25.382 seconds and subsequently queued the empty rows). Linux SDL replay uses the translated original code;
interactive Windows installation still requires verification on Windows.

Packaging now uses Gold Edition for the Windows program, default install folder,
shortcuts and new registry keys. The full setup embeds the complete public 0.6.1
base assets with a pinned SHA-256 and the current rebuilt Windows executable.
Personal imports and saves are not bundled. The stable user-data folder and old
save-part name remain compatible.

The supplied legacy save additionally contains 369,378 completely empty staff
rows with marker zero rather than 0xbd. They have canonical IDs, kind 6, no
names/common name/job, club, player data or NPC data. The retirement exclusion
now recognizes this legacy empty representation as well. Named people remain
excluded from this inference. The translated scanner test retains byte-for-byte
CPU/FPU/memory/RNG equivalence for five non-placeholder controls and reduces
11,984 dummy retirements / 71,802,136 comparisons to zero. The marker-less legacy
case is also covered by the queue-migration test.

The final offline installer is 425,484,307 bytes, SHA-256
`e4b020181126309431faab9b011bc6d6fd25873a479e685adaf4833862e65f98`.
`check_installer.py` verified the PE/version/icon/system DLL imports, all 849
base-asset hashes and exact NSIS log membership. GitHub Actions failed at startup
without jobs, and Git LFS rejected upload because this repository's budget is
exhausted. Delivery therefore uses an installer-only orphan branch with five
Git-sized pieces and an NSIS launcher. The downloadable GitHub ZIP is complete
and offline. The launcher assembles the pieces, verifies SHA-256, then runs the
full installer; byte-identical reassembly was checked locally. Interactive
Windows launcher/installation behavior remains to verify on Windows.
