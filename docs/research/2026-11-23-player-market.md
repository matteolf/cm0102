# Player offers and lower-club loan requests

Original 3.9.68 instructions were read directly from `original/cm0102.exe` with objdump before implementation.

## Player actions and original services

- `0x888af8..0x888b0a`: profile action **5** opens the native transfer/squad-status screen (`0x8f6770`). The new **Trasferimenti** submenu follows that action. It uses the same native popup hierarchy and `player_actions_popup_position` left-opening path as the other submenus, in both profile and right-click views.
- `0x842320..0x8423b5`: native transfer listing, including normal listing news and reactions. `0x8442b0..0x8442c8`: loan listing sets main-contract byte `+0x4e`, bit 2. These are availability flags; no bid is fabricated and no response is forced.
- `0x842c00..0x842dfe`: original player broadcast stops after five interested clubs and can also discard low-reputation players without `force`. It cannot implement an all-club invitation by itself.
- `0x842e10..0x8437f3`: native assessment for one player/club/position mask, with existing-target, human-control, work-permit, budget, wage, position, willingness and cooldown checks. The new broadcast visits **every other real club**, irrespective of nation, league selection and reputation, and delegates the assessment here. National sides and the player's own employer/current side are not receiving clubs. Human clubs retain their native manual control.
- `0x8427d2..0x8427eb`: the shortlist manager is `[ [0xde1f54] + 0x856 ]`. `0x849ce0` finds an existing target slot. `0x5b7d20` supplies the player's native position/side mask; the role-editor wrapper remains authoritative.
- `0x600c90`: current-human-manager ownership check. State records at `[0xae2d0c]`, 79 bytes per staff member, contain main and loan contract indexes. Contract table `[ [0xae1050] ]` has 80-byte rows, capacity at manager `+4`, used count `+8`. Existing loanees, unmatched IDs, invisible future players and players without a matching main contract cannot be offered again.

Invitations are processed at the original main idle poll, at most sixteen club visits and about 1.5 ms per slice (a single native assessment is indivisible). Each queued job records player ID, name hash, birth date and employer, so transfers or identity changes cancel a stale invitation. Repeated clicks do not duplicate a pending invitation. Progress and final interest counts are logged. A versioned, checksummed `GOLDMRKT` save suffix preserves the current club cursor; native shortlist pairs preserve actual interested clubs.

## More loan-request opportunities

Read `0x84aa17..0x84ab69` in the original. The loan branch retains its native eligibility, availability, pending-offer and transfer checks. It then compares random rolls against the club reputation/slot valuation. At the final gate `0x84ab50` (`7e 47`, `jle 0x84ab99`), a failed roll can be reconsidered only for a currently loan-listed player:

- A borrower at least 500 reputation points below the parent gets the relaxed comparison `roll * 2 > threshold`.
- A borrower in a lower domestic division, without greater reputation than the parent, gets `roll * 3 > threshold`.
- Other targets keep the exact original branch outcome. No extra RNG is consumed.

These factors widen **one conditional attempt gate**; they do not multiply the final global probability of a completed loan. `0x842740` still checks player willingness (the original 3.5 interest threshold at `0x8427eb..0x8427fb`), dates, contract expiry, loan legality and terms before `0x8bed60` creates an actual offer. All subsequent club/player decisions, wage share, squad limits and the existing AI goalkeeper-retention guard remain in force.

Club reputation is signed 16-bit at `+0x80` (`0x84aaeb`). Club division `+0x57` references a 107-byte competition record; level is signed 16-bit `+0x69`, higher meaning a higher division. See the native level reads `0x4c63a9..0x4c63bd` (previous-division field `+0x5b`) and comparator `0x905d07..0x905d11` (higher first). Cross-country division levels are not compared.

## Unlimited real interests without a four-bit overflow

The original pair arrays grow in batches of 100 (`0x8423f0`) and are saved normally; they are not limited to fifteen entries per player. But the compatibility count in staff state `+0xb` uses only four bits:

- `0x84270e..0x842731`: adding an AI pair increments that nibble, otherwise wrapping 15 to 0.
- `0x844013..0x844037`: removing an AI pair decrements it.
- Original `0x842c3e..0x842c46` and `0x842d3c..0x842db3` use the nibble for the legacy five-club broadcast limit.

After native pair additions (`0x8423f0`) and status/removal updates (`0x843e10`), the wrapper derives the count from the original player-sorted pair table (`self +0`, count `+0x10`, capacity `+8`; comparator `0x757ea0`). It excludes human-club pairs using the same original `0x600a50` check and saturates only the compatibility nibble at 15, preserving the high bits. All actual interests remain in the full native arrays and may exceed fifteen. Save/load uses those same native arrays, not a second interest database.

## Validation limits

Focused checks cover menu placement and left opening, invitations to all clubs including foreign/high-reputation clubs, bounded progress and cancellation, save/resume and the full season-part chain, and more than fifteen interests. Native suitability/financial/contract calls are service doubles in these tests. Windows compilation checks translated signatures. A live market simulation has not been run, so actual offer frequency and UI appearance still need user playtesting.
