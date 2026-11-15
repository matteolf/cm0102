# June rollover performance — 2.07 preview 3

## Supplied log

Gold-diagnostic.log (15 November 2026) contains 430,210 staff, 376,916 players
and 11,006 clubs. On the evening of 19 June 2001, `day: season rules` takes
233.075 seconds. The data-update bar is 0/72 at 14:54:48.344 and reaches 72/72
at 14:58:41.418; drawing accounts for only 0.163 seconds of the whole bar.
Historical intake and youth synchronization are each reported as 0.000 seconds.
The 20 June pass starts at 15:00:09.568 (0/40) and reaches 3/40 at +8.303
seconds. The log ends there: its complete duration and remaining bottlenecks
cannot be measured from this attachment. The intervening save is a separate
operation, not included in the 233-second season-rules measurement.

## Preserve the season boundaries

Original 0x5d5ae0 compares each league-table entry's update day (+0x15) with
the current date at 0x5d5bc8. The previous-day branch at 0x5d5e21 invokes club
records (0x447880), player history (0x7c1350), finance rollover (0x59cdd0) and
staff records (0x86d6e0). These functions and their callers were disassembled.
The update-day branch starts competitions at 0x5d5d1c and builds simulated
club groups via 0x84b940. Results, play-offs, annual accounts and draws share
these boundaries. The optimization does not move them to arbitrary June dates.

## Scoped history I/O reuse

FILE_LLIST::add_node (0x58e340) repeatedly calls fopen at 0x58e377 (ab),
0x58e4cc/0x58e5c7 (r+b), seeks, writes and closes at 0x58e98c.
FILE_LLIST::add_node_list (0x58e9b0) does the same for a node list.
FILE_LLIST::get_nodes (0x58f120) opens at 0x58f224 and reads the chain before
closing. These bodies were inspected, rather than relying on function-map names.

During the season pass, these three operations may retain up to eight idle
OS descriptors. Guest FILE objects and guest handles still close normally,
original writes/flushes still execute, and every logical reopen resets its
position. Access/disposition, path, current directory and game/user roots
are checked. Read-ahead is initialized as on an ordinary open. No .sav stream,
truncate or exclusive-create operation is pooled.

The cache is invalidated on other opens, deletion, rename or memory-overlay
changes. Promoting a game-folder file to the user overlay invalidates cached
readers of the old physical file. Idle descriptors close at pass completion,
including an unwind; still-live guest handles are detached from the cache,
not prematurely closed. An eight-entry LRU bounds OS-handle use. I/O errors disable reuse for the rest
of that pass, retaining ordinary open/close recovery.
`RECOMP_SEASON_IO=original` selects the original open/close behavior.

## Exact simulated-club sort

The pure interchange sort at 0x84bbb6–0x84bc48 is ported to a native loop.
It retains the original strict comparison, equal-reputation ordering, swaps,
three stack locals and live registers. The following shuffle at 0x84bc4a is
unchanged, so its RNG stream and resulting club groups are preserved.
This is not a replacement with a stable sort or a different tie breaker.
Allocation failure, invalid IDs or inconsistent counts retain the original
path. `RECOMP_JUNE_FAST=original` also selects that path.

## Diagnostics and verification

The log now identifies each rule kind, the four previous-day steps, competition start
and simulated-group construction, plus history descriptor reuse/open counts.
This exposes the individual operation if a subsequent log still shows a pause.

- 60 differential cases execute the actual translated original sort block and
  its optimized counterpart, comparing all CPU registers, stack locals and
  output IDs. Cases include empty/singleton arrays, repeated reputations,
  ascending/descending values and signed reputation values.
- A 6,000-club test takes approximately 0.05 seconds in the translated block
  and 0.01 seconds in the native loop on this cloud machine. This is a loop
  measurement, not a measured speed-up of the user's whole June rollover.
- 128 appends produce identical bytes with one new history descriptor;
  alternating 128 appends and 128 reads requires two opens and 254 reuses.
- File-layer tests cover position reset, rename invalidation, live-handle
  cleanup, LRU eviction and game-folder-to-user-overlay promotion. Address
  and undefined-behavior sanitizers pass.
- Existing historical memory-file/AI-file regressions pass.

The user's save was not provided. The complete 20 June pass and its actual
wall-clock improvement have not been replayed on that career.
