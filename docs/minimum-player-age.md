# Minimum player age

Imported historical people remain catalogue records until the intake admits them;
they are not player records or squad members before admission. Separately, the
screen and selection guards cover under-12 players already present in a selected
database or an older save. These guards use the loaded date of birth and game
date, not the cached age byte. The player becomes visible on the twelfth birthday.
Unknown or malformed birth dates, non-player staff and temporary virtual players
keep their existing behaviour. No birth date is invented.

The guards cover the original and extended club squad lists, the club-owned youth
lists and tactics chooser, the assistant picker, manual selection, existing youth
selections, player searches including scout and shortlist sources, and the staff
profile opener. Search arrays are compacted before the original computes its
counts, including arrays retained in an older saved screen. The underlying club
roster is retained, so the birthday reveals the same player without recreating or
duplicating his contract.

Original code inspected for the hooks:

- `0x4841d0`: club list builder. It reads the explicit 50-pointer source at
  `0x48421a`, falling back to club `+0xd7`, and tests player data at `0x484253`.
  The existing extended list builder now also handles classic or explicit lists
  containing hidden players, preserving the remaining original filters.
- `0x7af600`: player-search duplicate test, thiscall with one staff-pointer
  argument (`0x7af63b`) and `ret 4` (`0x7af6cb`). The main builder calls it at
  `0x7afcf6` and skips a candidate on a true result (`0x7afcfd`). Hidden players
  take that rejection before any array/count mutation.
- `0x7af870`: scout/shortlist search-row insertion. It reads the staff ID at row
  `+0xc` (`0x7af9e6`) and returns with `ret 4` (`0x7af8ef`). The main builder's
  scout-copy loop calls it at `0x7affe2`; that call does not test its return.
- `0x7af160`: search fill reads the source row count from screen `+0x1f6` and
  array from `+0x1ee` (`0x7af3ca`, `0x7af3e0`). Rows are 45 bytes
  (`0x7af452`), with staff ID at `+0xc` (`0x7af492` relative to row `+0x2b`).
- `0x8702a0`: shared staff-profile opener, cdecl. Argument 0 is the staff pointer
  (`0x8702a8`); it pushes the profile screen at `0x8703dc..0x87040b`. Rejecting
  before that operation prevents stale links from opening a hidden profile.
- `0x896a90`: original selection setter, thiscall with four stack arguments,
  returning with `ret 0x10` (`0x896c5a`). The staff argument is loaded at
  `0x896af3`. The existing wrapper rejects hidden players before promotion or
  writing the original selection; the shared getter `0x8968f0` also hides stale
  selections.

Validation: `tests/intake/test_player_visibility.c` exercises birthday boundaries,
future and unknown dates, non-player and virtual records, search row counts,
profile guards and selection ABI. `tests/roster/test_roster_screen.c` additionally
checks classic and explicit 50-slot sources. Existing youth-runtime and dynamic
picker tests remain applicable. These are synthetic engine fixtures, not an
end-to-end Windows playthrough.
