# 3.9.68 supplement and per-attribute source selection

The previous native catalogue chose one earliest observation's complete player
record. Later source attributes were discarded, and runtime admission skipped
identities already present in the selected base. Two further problems affected
admission: catalogue English club/nation names could differ from translated live
names, and CM's configuration search accepted a blank historical reserve person
as a wildcard match.

The catalogue now combines database-scale fields independently of the identity,
birth and first-career-club policy. Positive attributes/reputations/positions use
maxima; dirtiness (player 0x25), injury proneness (0x2d), and controversy (staff
0x58, personality index 2) use minima. Known values prevail over zero/invalid.
Random PA uses existing intake's -1=130/-2=175 rank. Import order, archive order,
and incremental import give the same bytes. Personality occupies former reserved
pack bytes 422..429; BOSINPK1's 432-byte ABI remains unchanged. GLDIMP01 catalogue
version 2 accepts v1 rows, invalidates their source deduplication fingerprints,
and requests re-selection of original ZIPs. Discarded source values cannot be
reconstructed from the old cache. Python export implements the same policy.

Existing starting players receive the combined database-scale attributes at the
pre-ID boundary, before native initialization. Duplicate full-name matches are
not modified. DOB, club, IDs and contracts are unchanged. The original initializer
still fills unknowns and encodes CA-relative attributes. Corrected missing-value
preservation to include acceleration/aggression/agility (0x1b..0x1d), not just
0x1e onward. This stage does not run on normal save load or annual player growth.

English aliases read a bounded club/nation prefix of eng.lng. They use native
club old-row mapping after trimming, stable nation IDs and the existing ambiguity
map. They do not rename live records or guess a club from an unmatched nation.

Full startup with a large import reproduced Database.cpp 13126 at native
0x53b3d0, called from configuration instruction 0x7a4a26. The supplied person was
an unnamed historical reserved staff row (id 8462), with a null nation. This also
reproduced with the new attribute merge disabled. The native configuration person
search 0x7a50f0 skips null name pointers instead of rejecting a row, making such a
row match any requested name. Instruction override 0x7a52fe now advances past
rt_historical_slot_unused rows using the native next-row path. It does not suppress
the database assertion or skip named people.

Validation completed:

- Native import with ASAN/UBSAN; all 24 source selection orders; incremental
  deduplication/rollback; v1 catalogue reimport; max/min personality/skills.
- Offline catalogue: 13 passed, one optional external real-database fixture skipped.
- Ten focused CTest tests: options, starting players, intake/runtime, initial best
  values, translated admission, corrupt pack, unwind, catchup, manual cache, names.
- Original startup attribute conversion: 4,000 cases; missing first three skills
  retain original resolved values while absent positions remain absent.
- Original entire configuration search executable regression: original incorrectly
  returns reserved row, patched finds later named player; missing person returns
  zero; live first-row matches and callee-saved registers/stack retained. Patched
  instruction mnemonic/operands checked against the original executable.
- Bundled original 3.9.68 Data tables: 88,693 ready identities, 32,825 held for
  identity review. Python/native exported rows and CRCs byte-identical.
- Linux and Windows compiled, Windows PE/version/icon/import checks passed; NSIS
  embeds the latest executable plus game/Seasons/3.9.68.zip.

Private full-startup logs, generated catalogue and test data remain under work/;
they are not repository artifacts. Interactive Windows installation is untested.

Full native new-game smoke also reached the first news screen with the real
3.9.68 supplement over the 3.9.60 base (small database, England playable).
Startup applied source attributes to 68,220 pre-trim original records; the
retained world then admitted about 23,000 further identities. The small world
cannot resolve all catalogue clubs, and incomplete placements are reported;
this is not proof that every catalogue identity is available in every setup.
The original Database.cpp 13126 modal no longer occurred. Native initialization
plus admission reached manager entry in about 19 seconds in this environment;
the scripted workflow reached first news at 32.35 seconds (includes deliberate
UI waits). These are not Windows/user-database performance measurements.
