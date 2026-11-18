# Assistant menu on native Tactics

Original PE 3.9.68 read with capstone before changes:

- Tactics build 0x899ea0 creates an area at 0x89a1c9, coordinates
  (110,80)-(360,100), two equal-width columns. Tactics is column 0 at
  0x89a20f; Edit is column 1 at 0x89ace7. Extend to x=485 / three columns,
  retaining both original 125px cells exactly. Add Assistant in column 2
  after Edit, preserving the original cell call's full Cpu result.
- Input 0x89f710 reads the Tactics_Screen pointer from node slot 0. Its ctor
  0x8a75b0..0x8a75e5 stores club +0, match +4, team +8, historical record +10
  and penalty-only mode +14. 0x8a80d6 checks +e40 before apply_changes.
  Extend only an editable own-club non-match, non-history, non-penalty page.
- 0x8ab5e4..0x8ab5f2 reads the native live club selection via 0x8968f0
  outside a match. Therefore the same native selection storage used by the
  squad Assistant redraws correctly on Tactics, without replacing the object.
- The working formation starts at object+e44. 0x8a80e9..0x8a810a copies its
  0x18e3-byte block back only when applying the screen. Position masks at
  formation+12d are supplied to the existing picker_compute_view; scoring,
  eligibility and selection algorithms are unchanged. No early apply_changes.
- Captain cached at +4a20 is written back at 0x8a8174..0x8a81a4. Refresh that
  ID after a successful selection/clear/undo from native get_captain
  0x8976a0 (returns the stored staff ID at selection+52, not a pointer;
  0x897741..0x897750). This prevents closing Tactics restoring its old captain.
- Native undo query 0x897250..0x8972b7 and clear/undo 0x896fe0 are reused.
  The original Tactics/Edit handlers remain unchanged for all other widgets.

Assistant menu: existing best / match-fit / under-21 picker; clear/undo;
optional team views; club teams. Coach/scout assignments stay in the squad menu. The new IDs
7e60/7e61 are confined to the Tactics input handler. Existing squad and Under
menus remain available. No assistant decision-making changes in this release.

Tests cover original geometry/CPU return, picks using the working formation,
captain synchronization, unchanged working instructions, clear/undo, secondary
navigation and refusal on match/history/read-only/foreign pages. The UI runtime
smoke checks placement and interaction separately.
