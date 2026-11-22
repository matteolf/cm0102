# CA distribution after runtime intake growth

Original 3.9.68 code read from `/workspace/cm0102/original/cm0102.exe`:

- `0x5d393e..0x5d3a0c`: first relevant daily staff update allocates
  `PLAYER_N*2` sorted CA shorts at `0xae2d20` and `PLAYER_N*4` player pointers at
  `0xae2d24`, then clears the setup flag `0x9cd236`.
- `0x5d5882..0x5d58de`: sorts the pointer list by CA/PA and assigns the stored
  CA multiset using the **current** `PLAYER_N`, without another capacity check.
- `0x5d6200` is the ascending-short comparator; `0x5d6220` orders player pointers
  by CA then PA. `0x8303f4..0x83041e` frees and NULLs both original arrays.

Runtime intake can increase PLAYER_N after these allocations. Reusing the old
length reads outside the CA multiset and pointer list; a display clamp would
leave corrupt game values and derived relative attributes in place.

`ability_pool.c` invalidates these temporary arrays at the next daily staff
boundary after count changes, on the first encounter after load, or if either
allocation is too small. It requests the original initialization again, so
native sorting/development continue. No player CA or attribute is reset by
that helper; the new pool starts with current live values. Main-idle intake
is blocked during this boundary and the original operation.

Bounded background reconciliation additionally repairs only impossible CA
(<1 or >200), after valid live staff/player pointers, ID, catalogue alias,
complete birth and nation checks. Only the CA word is replaced from a valid
catalogue source. PA, relative attributes, contracts, IDs and valid training
changes are retained. The original exact pre-corruption CA is unavailable.

Tests cover growth into padding, loaded short tables, the screenshot values
-32/-21152, an unchanged valid developed CA, and preserved remaining 68 bytes.
Native private 1989 creation with the full catalogue completed with valid CA
at initialization and intake boundaries. It did not reproduce the screenshot
corruption end-to-end; do not claim that those screenshots alone prove this
specific cause. Named diagnostic scans are not included in the shipped build.
