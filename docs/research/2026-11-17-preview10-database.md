# Preview 10: native evidence and limits

User log, preview 9: repeated Database.cpp 13126 from 0x53b4ac,
then human_manager.cpp 2826 from 0x600c62 during daily contracts/staff,
club pointer 0x736d46bb, ESI=0. Final cleanup fails freeing 0x78389890
from 0x544f50 via 0x528503.

Original PE 3.9.68 was disassembled before adding wrappers:

* 0x53b3d0 is nation_get_team; NULL argument takes assertion 13126.
* 0x600a50 checks direct human club managers first. Fallback at 0x600bf2
  loads club+0x53 (country), calls nation_get_team at 0x600bfd and asserts
  2826 when that returns NULL. Clubs without country exist in original
  affiliated-team data. Return false only for a canonical, country-less club
  without a human manager. Human-manager cases retain original processing.
* 0x544f30 frees separately allocated language-cache arrays at self+0x20..3c.
  0x544f50 frees +0x24. It is not the player stats/reference table.
  Detach fields which are not current heap blocks before the destructor;
  valid allocations still go through the original free. The log does not
  establish why this language pointer became stale; this is a bounded cleanup
  protection, not a claim to reproduce the user's complete saved career.
* Original poll caller 0x7fcc19 also runs inside simulation/save processing.
  The reconciliation poll now respects nested daily/save processing guards
  and preserves FPU state as well as Cpu across its native callbacks.

Targeted fixtures cover the exact guards, nested poll exclusion, saved load
ordering, bundle source-key independence, manual-edit/deletion priority,
transaction rollback, corrupted pack refusal and asynchronous startup UI.
No user's .sav is rewritten by the installer/catalogue synchronizer.
