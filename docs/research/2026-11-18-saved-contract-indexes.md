# Persisted contract indexes and the two assertions

Read original 3.9.68 before modifying behavior:

- 0x4cf5a0..4cf5df reads the main contract index from the 79-byte per-staff
  table at [0xae2d0c]. Only negativity is checked; no count/owner bound exists
  before calculating [CONTRACT_MANAGER]+index*80 with 32-bit arithmetic.
- 0x4cf6d0..4cf710 does the same for the loan index at row+4.
- 0x4db5c0 loads contract.dat: count at manager+4, allocated capacity; manager+8
  used count. 0x4db84c..4db857 reads 80 bytes per modern contract. Records store
  staff ID at +0, club ID at +4. 0x4d04cd..4d04e0 copies the low six type bits;
  the loan lifecycle at 0x4c80fc..4c8114 distinguishes its ending type 7 and
  posts the type-6 loan-end news before end_loan.
- 0x843329..4cf5a0..0x843367 gets a contract then calculates a club pointer
  from its club ID without validating it. On the actual supplied career, the
  diagnostic reproduced a club argument exactly base-581, at 0x84336c.
  The ensuing 0x600a50 fallback calls nation_get_team(NULL), causing the exact
  Database.cpp 13126 at 0x53b4ac. The original log also shows 2826 at 0x600c62.
  Preview 10's guard only handled canonical club pointers, missing base-581.

Forensic checks of the supplied save found valid canonical staff, club and
nation IDs, valid nationality links for every national-team record, and all
138,800 serialized contracts with club IDs in range. The per-staff indexes
were inconsistent: 231 main links and further loan links; some bytes in the
auxiliary table match player data. The historical writer responsible for that
memory overwrite has NOT been conclusively identified. Do not infer nation
values or replace club records from this evidence.

Repair after successful complete load, before roster rebuild/intake; also check
before the daily contract pass and before saving. Build an owner index of valid
contracts, O(staff+contracts); preserve valid links and -1 absences. Repair only
invalid/out-of-range/wrong-owner links, distinguish loan types 6/7, exclude the
other slot, and resolve multiple candidates only with a unique employer match.
No candidate/remaining ambiguity: detach the invalid link, retain all contract
records, log counts. No random contract, club, salary or expiry is invented.
Only the first two dwords of affected auxiliary rows change. Preserve player
bytes, staff bytes, contract terms and all remaining auxiliary fields. A narrow
predicate guard also rejects noncanonical club pointers rather than reading
before/after the club table.

Actual replay: before repair reproduced 13126; after repair 185 links restored,
228 invalid links detached, zero unresolved candidate ambiguities. Both same-day
save and a one-day continuation saved successfully. Intake was enabled in the
initial comparison; it was disabled for deterministic save/round-trip checks.
This fixes identified contract links; it does not claim to reconstruct unrelated
auxiliary fields or establish the source of every historical corruption.
Personal saves and complete diagnostic logs remain outside the repository.

Differential same-day load/save control, with the repair replaced by a no-op:
all 26,662,370 bytes of player.dat and all contract.dat bytes match the repaired
round trip exactly. The ordinary native round trip changes four bytes in one
player relative to the input in both runs; no additional ability/attribute or
contract-term change is attributable to the repair. Reloading the one-day
resave reaches first-news and exits successfully without further index repair
or the original error messages.
