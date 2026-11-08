# Live roster rebuild: isolate invalid inferred loan parents

The live slot allocator used the strict diagnostic roster importer after game
creation. An out-of-range loan index or a contract owned by a different person
aborted the complete world rebuild, even though active staff club links and the
fixed cache had already supplied valid memberships. The caller then fell back
to 50 slots. This hides members beyond the fixed cache and can leave the original
join-club path without space when signing an uncontracted player. A transfer news
item alone is not evidence that a contract was committed.

The runtime now uses roster_rebuild_live: validate table spans and row IDs as
before, preserve active memberships, and omit only an invalid inferred loan
parent. Valid loans retain both rosters. The strict roster_rebuild API remains
available for diagnostics. No contract records or staff club fields are repaired
or invented by this change. Save pointer conversion and match views are unchanged.

Validation:
- Runtime test: 1000 existing members, stale index at used count, additional free
  agent, reset/rebuild, and an in-range contract owned by another person.
- tests/recomp/test_roster_join.py executes the generated original 0x53bd10
  against the actual runtime allocator, including 1000 original join calls and
  the stale-loan case. Only unrelated game services are stubs.
- Restoring the previous strict runtime selection makes that same generated-code
  test fail at the stale-loan count check (50 instead of 1000).
- Native roster rebuild, slots and squad-screen tests pass.

This reproduces a concrete failure path, not the user's particular save. The
full accepted-offer/news/contract transaction has not been run with that save.
