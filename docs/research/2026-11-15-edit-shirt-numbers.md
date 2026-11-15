# Change assigned shirt numbers for expanded squads

The user needs to reassign numbers after submitting the original list because a club can now contain more than fifty players. This change provides that minimum requested behaviour, without changing the supported shirt-number range 1–50.

Original code inspected before implementation (`original/cm0102.exe`, objdump):

- `SQUAD_MANAGER::get_squad_number` 0x85a760 reads the actual number from the main/loan contract `+0x3a` for the given club, with the original senior-side fallback (0x85a793..0x85a839).
- Setter 0x85a850 accepts signed numbers -50..50 (0x85a87f, 0x85a888) and writes the corresponding contract at 0x85a8da or 0x85a930. Zero removes the number. Its object is `[0xdd7ef0]`, as at 0x47b884.
- The original assignment input 0x47a9e0 scans fifty rows (0x47b809..0x47b851), then exchanges the two players' contract numbers with setter calls at 0x47b870 and 0x47b88a. It does not use HUMAN_MANAGER's fifty-entry view-selection table for that exchange.
- HUMAN_MANAGER::set_squad_number_player 0x601200 separately bounds its index to 0..49 at 0x60127c..0x60128e. Merely raising a visible constant would not extend these arrays safely. No signed byte limit or original table layout changes here.

The existing profile Actions menu now has **Squadra e numero di maglia > Numero di maglia (assegna/scambia)**. The same action is accessible by right-clicking a player. Number submenus contain at most 25 entries, below the native popup's 30-entry maximum. The existing full-menu fallback retains the native move/contract commands.

The change command rechecks current-manager ownership, visibility and membership in the complete dynamic club roster, including rows beyond 50. It uses the original contract getter/setter. A used number is swapped with the selected player's old number; when the selected player had no number, the former holder becomes unnumbered. `Nessun numero` releases a number. Duplicated target assignments are rejected rather than guessing which player to displace. Silent setter failure is checked with the getter and rolled back. Numbers remain in the normal saved contract data, requiring no new career or sidecar file.

Validation: an 80-member native regression covers player 76 receiving/reassigning/removing a number after the first fifty assignments, free/occupied numbers, upper boundary 50, rejecting 51, ownership, stale roster membership, duplicate rejection, negative native numbers, hidden future players, and rollback after a simulated missing-contract write. The Actions regression covers ordinary/right-click menus, full-menu fallback, unchanged native actions, and routing the number command. Both pass with AddressSanitizer and UBSan. A complete Windows UI session is not available here.
