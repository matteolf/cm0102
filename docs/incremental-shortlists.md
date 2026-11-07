Incremental AI shortlists

Original evidence (cm0102.exe 3.9.68)

- 0x839a80 allocates per-club 9-byte records and 40 slots of 37 bytes; target IDs at slot+0xf and +0x13 start as -1 (0x839c0a/0x839c17). It builds global position indexes via 0x839cf8.
- 0x839e60 scans every person twice for 16 categories. Predicate 0x844300 accepts non-player data in category 15 at 0x844464..0x844479, so dormant historical rows with allocated +0x69 data could become candidates. The shared visibility guard now excludes dormant reserve and under-12 players while preserving genuine staff/adults.
- 0x83a1b0 performs three distinct jobs: initial club squad assessment (0x83a227), employee contract/value initialization (0x83a264..0x83a6ab), and per-club budget/target preparation (0x83a704). Thus the visible label is not a precise inner-operation timer. A third checked override at 0x83a264 skips tagged dormant rows directly to the original next-person block at 0x83a697; real contract/value initialization stays intact.
- The budget routine 0x83b6e0 calls expensive target search 0x83f3a0 at 0x83bab7; its caller reads slot+0xf, not the return value, at 0x83babe. Target search pops three arguments; its no-target path sets slot+0xf=-1 at 0x840d62.
- Daily engine code rebuilds position indexes every 30 days (0x5cda25..0x5cda46), sorts them at 0x5cda56, and selectively updates club shortlists at 0x5cdd15. It does NOT refresh all clubs immediately: its age/random gates span 0x5cdcce..0x5cdd10. Relying on this alone would delay initially empty lists.

Behavior

Keep initial structures, roles, budget and contract valuation initialization. Defer only the initial budget-to-target call, guarded by new-game context and return address 0x83babc. Queue canonical club IDs once each. Do not defer manual player lists or all startup work.

Candidate search now operates on bounded LOCAL start/end indices. The checked override at 0x83fa03 replaces the local zero start after the original count load at 0x83f9fc; original 0x83fa07/0x83fa0e store end/start for 12-byte candidate iteration. Shared index pointers/counts are unchanged. Cursors rotate by club/category/list side. The second checked override at 0x83fa25 maps at most 64 local loop indexes into sorted strata spread over the whole original candidate index. Successive turns advance within each stratum, so high- and low-value candidates are represented from the first batch; successive batches cover every row. This is a gradual search, not the same instantaneous global optimum as a full original scan. No-target searches with unfinished windows queue the club for later work; completed targets remain in the original structures.

Per morning/afternoon/evening turn, ordinary AI receives 1024 candidate entries and the pending worker has a separate 1024, for at most 2048 allocated candidate entries in a known world. The worker runs at most eight clubs per turn and checks a 100ms SOFT time budget BETWEEN clubs. An individual original club update cannot be preempted at exactly 100ms; candidate windows bound its search work instead. This changes when AI targets are found and spreads initial recruitment over subsequent turns.

The human-turn hook (0x5cde40) runs the worker once per game-date/time-period key, preserving caller CPU state. It uses the normal 0x83a730 cleanup/assessment/budget update with its original-entry bytes registered in callbacks.py. Ordinary daily AI continues to run. Missing original slot target IDs reconstruct unfinished work after loading a save. Already found targets persist normally. Native scan cursor offsets restart on reload; no save format changes. AI target timing and the particular candidates selected can differ from the old full scan.

Other reserve consumers checked in current runtime sources: coach/scout reconstruction requires a canonical club link and matching staff job; roster/training collection requires actual club membership/player data; national player fill requires player records. Dormant rows have no club/player link and cannot satisfy these checks. Search/profile visibility and language initialization were already guarded. This is a targeted audit, not a claim that every instruction of the original executable has been inspected.

Verification

Native regression tests cover reserved-staff exclusion, real staff/adult/child handling, initial deferral call-site guard and argument cleanup; bounded windows, wrapping cursors, separate turn quotas, FIFO club rotation, once-per-turn processing, soft time budget, caller CPU preservation, completion and save-state queue reconstruction. Address/undefined sanitizers pass with leak detection disabled because LeakSanitizer cannot operate under this executor's tracing. Full Windows gameplay and performance must still be verified using installed game data.
