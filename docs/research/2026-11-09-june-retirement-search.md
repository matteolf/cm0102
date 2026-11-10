# Late-June retirement search cost

The reported long updates around 20 June have not been reproduced with a user
save or timed log. Original `is_player_regen_day` at 0x5d6250 requests a
retirement scan on zero-based days 0, 80, 173 and 250. Day 173 is 23 June in
2001, or 22 June in a leap year; this does not establish that the reported
20 June pause is this scan. Other competition, contract and staff updates keep
their existing timing.

The complete original periodic scanner at 0x7a5790 contains a repeated search:
0x7a5852..0x7a586c linearly checks the retirement queue for every eligible staff
ID. Skipping unused historical slots does not remove this cost for real people.
With S eligible staff and R retirement rows the lookup work is O(S * R), and
appending more retirements during the scan can make it quadratic in S too.

The daily wrapper now creates an ephemeral first-row index for the duration of
this synchronous scan. The instruction override at 0x7a5852 reproduces the
original search's registers and flags on both a first match and a miss. The
queue itself remains unchanged. Original append at 0x7a8510 writes a new final
26-byte row and can relocate its storage (0x7a853f); the index reads current
storage and indexes each appended row once. Original sorting at 0x7a58d5 runs
after the last lookup. The index is freed on normal return and unwind, never
serialized, and rebuilt at every scan. Invalid lengths, noncanonical IDs or
allocation failure retain the original search. Lookup work becomes O(S + R),
with four bytes of temporary host memory per staff row.

The executable regression runs the complete translated scanner and unemployment
helper with external services doubled. On 20,000 named staff, including existing
duplicate queue IDs and newly appended retirements, the original lookup performs
287,092,636 comparisons; the indexed version performs no linear comparisons.
In this environment that synthetic scan took 0.098 seconds versus 0.001 seconds
without sanitizers, or 0.516 versus 0.002 seconds with ASan/UBSan. Those are
fixture timings, not expected savings in a running Windows career. Entire guest
memory, final CPU/FPU and random-call counts match. Existing dormant-row
regressions still pass. Unit tests separately cover relocation, appends, first
duplicate, malformed counts, out-of-range IDs and cache lifetime. Diagnostic
wrapper tests verify scan activation and the original result/stack contract.
The full 11,747-function translation also completes with the instruction
override validated against the original; runtime-symbol checks pass.

This optimization keeps original dates and does not move retirement decisions
across days. It does not claim to fix the reported attribute loss or the
consecutive Database.cpp 13126 / human_manager.cpp 2826 errors; those require
reproduction separately. The exact June pauses still need the user's timed log
or pre-pause save to identify all expensive phases.
