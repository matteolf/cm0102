# 8 September stall: reserved historical rows enter retirement scans

The supplied diagnostic log loads an existing 2001/02 save. Database load takes
4.061 seconds and game-data load 4.888 seconds. It then advances normally from
6 August to 8 September. The final completed phase is youth matches, day 250,
ending at total +1670.321 seconds. That END does not identify youth matches as
the blocked operation. Original 0x5cda0b calls the season/youth pass; subsequent
work includes national teams, finances, retirement processing, regen processing,
training week bookkeeping, and the periodic retirement scan.

Original is_player_regen_day 0x5d6250 returns true for 0, 80, 173 and 250. In
2001, day 250 is 8 September. Original normal-day code calls the scan at
0x5cdaa9 when that predicate succeeds. The actual trigger function is exercised
in the native-code harness for days 249/250/251.

The scanner 0x7a5790 walks all staff. At 0x7a5852..0x7a586c each eligible member
linearly searches the existing retirement list before its eligibility helpers
run. Unemployment helper 0x7a8050 explicitly accepts a person with both player
and non-player data absent: 0x7a8081 sets bl=1 and 0x7a8130..0x7a8189 fills an
immediate retirement with reason 0x10. Those are ordinarily disposable empty
records, but historical intake deliberately preserves hundreds of thousands of
such records as future identities. The marker is bd at staff+0x6d and kind 6 at
+0x5f. Materializing a historical player clears that marker.

The new guard at 0x7a5806 excludes only canonical, marked unused records without
a club, player data or non-player data. The existing guard's original age
comparison and flags remain for every other record. The initial-list loop gets
the equivalent guard at 0x7a594b. Real players, non-playing staff, employed
records, unmarked identities and malformed IDs continue through the original
paths. No global retirement option or fictional-youth switch is used as a
substitute for this identity check.

Old saves can already contain dummy retirements. Before native processing
0x7a59e0 or periodic scanning 0x7a5790, the 26-byte retirement list is compacted
stably, removing only IDs satisfying the same unused-row predicate. All bytes
of retained records, their order, the allocation pointer and capacity survive.
Invalid IDs are preserved for the original validation. The helper is idempotent
and consumes no random numbers. Empty future rows therefore remain available to
historical intake instead of being retired and recycled as fictional people.

Validation executes the complete original translated scanner and the complete
original unemployment helper with doubled external services/storage. For 12,000
rows, the original enqueues 11,984 dummy retirements and makes 71,802,136 linear
list comparisons. The patched scanner enqueues none and makes no comparisons
for those rows. Five non-placeholder variants have identical entire guest memory,
CPU/FPU state and random calls. This is a synthetic reproduction of the concrete
algorithmic fault; it is not a complete simulation of the supplied save. Native
unit tests also cover stable migration, allocation retention, invalid-count
pass-through and diagnostic ABI preservation. Ten focused tests pass, including
current main's Under screens, player Actions, chosen start date and intake.

The log separately contains 64 CreateFileA failures for club cup history.tmp
followed by byte 01 instead of the expected filename terminator. Two other
r+b open failures are human-events files and do not by themselves prove corrupt
data. The invalid history filename's writer is not established. FILE_LLIST stores an
owned strdup of its immutable filename in field 0 (constructor 0x58e280,
destructor 0x58e330); its record size is field 4. A host snapshot is now recorded
only when the constructor receives a valid club cup history.tmp path. An
additional rule accepts the exact original constructor call 0x442ca6 (validated
by callsites.py) with record size 11: if its fixed basename is followed by exactly
01 and NUL, that extra byte is removed before strdup. This known internal call
cannot receive an arbitrary user-selected filename. Other callers and other
suffixes are not modified.
Before fopen, restoration is permitted only for that same live object/pointer,
unchanged record size, unchanged full path prefix, and a recorded NUL changed
to exactly byte 01. Only that terminator is restored. Other corruption, an
already invalid constructor argument, changed ownership, and other byte values
are diagnosed and left to the original. No arbitrary filename suffix is stripped.
The original native path assembly, bounded path copying, strlen, strcpy, strdup,
FILE_LLIST constructor and destructor pass 48 alignment/folder cases with an
allocator prefilled with byte 01. Controlled corruption tests verify the narrow
restoration, observation without writes, prefix/ownership/other-byte guards and
unregistering destroyed objects. Separate injections verify pre-construction
restoration at the validated callsite and refusal to modify the same malformed
name at another caller. This rules out a routine off-by-one in those
normal construction cases; it does not identify the write in the user's game.
Phase checks record when damage is first observed, and failed native fopen logs
include the guest caller, path address and known terminator byte. Previously
failed history writes are not reconstructed by this change. New BEGIN/END traces cover national
teams, finances, retirement processing/scanning and regen-queue processing.

The exact user save and full Windows data are unavailable here. End-to-end
confirmation at that same Continue operation, and the origin of the filename corruption,
remain unverified. The Windows update includes current main through PR #37;
all newer Under/date/player-actions implementations remain included.
