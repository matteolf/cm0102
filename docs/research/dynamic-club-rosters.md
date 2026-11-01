# Dynamic club rosters: experimental storage, not enabled in the game

The objective is to remove the 50-player limit for each club. This change only
implements the storage core and a read-only diagnostic connection to the runtime.
It does **not** remove the limit in CM 01/02: Bosman Edition. Extended membership
does not drive the game's slots or screens, and the new byte format is not yet
written to or read from a game save.

## Original inspected

The input supplied for this work matches the expected original 3.9.68:

```
7192576 bytes
SHA-256 0c78e7da6d0bcb4603fa179449bbe6d1b6b5e1c627a22c445d14d489bd9bff86
```

Disassembly of `0x53c590` with GNU objdump confirms two fixed slot walks:

- `0x53c642`: `add edi,0xd7`; `0x53c648`: `mov ebp,0x32`;
  `0x53c6bf` advances the pointer four bytes, `0x53c6c2` decrements the
  iteration count and `0x53c6c3` branches back to `0x53c64d`.
- `0x53c6df`: `lea edi,[eax+0xd7]`; `0x53c6e5`: `mov ebp,0x32`.

The first walk increments a **byte** counter at `0x53c6bb`. Widening only its
iteration limit would still leave the result overflowing for large rosters.
These addresses are evidence of fixed assumptions, not approved patch sites.
No instruction at these addresses is changed by this implementation.

The handwritten `include/database.h` declares `staff_t *squad[50]`, and
`src/recomp_rt/win/picker.c` independently uses `Candidate c[50]`, `taken[50]`
and `COLUMNS (50 + SLOTS)`. The latter is used by the recompiled game's
assistant picker. Changing the database header alone does not change that
runtime or the translated slot walks.

## Read-only runtime connection

`win/roster_shadow.c` wraps the original join (`0x53bd10`) and leave
(`0x53c190`) functions. Both are cdecl. The original runs exactly once,
including its failures; the wrapper neither replaces its return value nor
writes any guest memory. Only `RECOMP_ROSTER_SHADOW=1` enables the diagnostic
import after each call. The import is skipped while the runtime is unwinding.
It is a whole-table diagnostic intended for development, not an optimisation
or an option that enables large squads. There is no public settings entry.

`roster_game.c` rebuilds membership from the staff table at `[0xae23bc]`,
count `[0xae2364]`, with `0x6e` bytes per row. It includes rows with player
data at `+0x61`, an active club at `+0x39` and job 11, 12, 13 or 15 at `+0x3d`.
National selection at `+0x24` is deliberately a separate relation. The club
table is `[0xae23b4]`, count `[0xae235c]`, stride `0x245`; its final twice
`[0xae2350]` rows are national sides and excluded. Table spans, row IDs,
club alignment and club IDs are checked before committing a new map.
Failed imports retain the last complete diagnostic map and report an error.

The relevant original instructions have been inspected and are checked by
`tools/recomp/roster_sites.py` during translation:

- `0x53bd10` and `0x53bd8f` read the join's first and second cdecl arguments.
- `0x53c12f..0x53c139` write the active club at staff `+0x39` and job at `+0x3d`.
- `0x53c190` sets up the leave frame and reads its first argument;
  `0x53c271` reads the active job and `0x53c539` clears the active club.

The existing `loan_release.c` distinguishes a main contract's club from the
active club link of a player on loan. Import must not replace the active link
with the main contract owner. The importer does not alter or interpret the
contract records themselves.

The synthetic guest-memory tests import 3000 active players from one club,
cover combined staff/player jobs and independent national selections, and
re-import after moving both tables to different guest addresses. Corrupt table
spans, mismatched IDs and unaligned club links preserve the previous map.
Wrapper tests use original-function test doubles: each must be called exactly
once, with unchanged resulting guest memory and CPU, including rejection and
unwinding. These are **not** gameplay or differential tests against translated
original functions.

Rebuilding from active links demonstrates how stable IDs can survive pointer
relocation. It does not establish that the original save/load path accepts
players missing from its fixed slots; actual archive and gameplay tests are
still required before changing those slots.

## Storage core

`src/recomp_rt/roster.[ch]` stores active club membership by stable staff and
club IDs, sorted by staff ID. It has no configured player limit per club;
capacity grows with allocations. Physical memory, `size_t` and the 32-bit
stable-ID space remain finite. `UINT32_MAX` is reserved for "none"; zero is
a valid ID.

One staff ID can have one active playing club. Main contract ownership, loan
contracts and national team selections are separate relations and must not
be inserted into this map as simultaneous memberships. Transfers check the
expected old club and change one record, without a remove-then-add gap or an
allocation. Listing reports the full count even when the caller's output
buffer is smaller; callers must not confuse copied entries with total entries.

The experimental byte format is eight magic/version bytes `BEROST01`, a
little-endian u32 count, then that many `(staff ID, club ID)` u32 pairs in staff
order. It contains no pointers or native structs. Decoding validates length,
IDs, order and uniqueness before replacing the destination. A truncated,
invalid or unallocatable input leaves the previous roster intact. There is no
integrity checksum; adding an archive part will also require the game's
normal save error handling.

## Integration still required

1. Inventory every translated club-slot read, write and bound, including
   temporary buffers and small counters. Distinguish playing clubs from
   national teams and competition registration; their limits have separate
   meanings.
2. Define and implement import/rebuild rules from legacy slots, staff links,
   main and loan contracts. Check out-on-loan and reserve sides explicitly.
3. Route joining, leaving, loans, releases and retirements through one
   membership operation. Add checked hooks only after inspecting the original
   instructions and calling conventions at each affected function. The current
   join/leave diagnostic wrappers are read-only and do not implement this step.
4. Convert screens, assistant selection and game-day candidate lists to the
   dynamic count. Audit signed bytes, stack buffers and array dimensions.
5. Add a versioned save archive part, restore it transactionally, and define
   old-save import and older-build rejection. The codec alone does not provide
   game save compatibility.
6. Exercise at least 51, 256 and 1000 players in the actual game: purchase,
   loan both ways, release, selection, match, save/reload and season change.

The core has no dependency on the original or SDL and can be checked with:

```sh
cc -std=c11 -Wall -Wextra -Werror -Wpedantic -Isrc/recomp_rt \
  src/recomp_rt/roster.c tests/roster/test_roster.c -o roster_test
./roster_test
```

The tests cover a 5000-player club, transfers to a 3000-player destination,
duplicate and wrong-club operations, partial output buffers, a known
little-endian byte sequence, round-trip loading, every truncated prefix of a
large encoded roster, malformed counts and duplicate IDs, plus 30000
operations checked against an independent ownership model. On GNU linkers,
`-DROSTER_TEST_ALLOC_FAILURE -Wl,--wrap=malloc -Wl,--wrap=realloc` also tests
allocation failure and rollback. The CMake test target is `roster_test`.

AddressSanitizer and UndefinedBehaviorSanitizer passed with leak detection
disabled: this executor's ptrace environment prevents LeakSanitizer from
running. A full game build or gameplay test has not been performed.
