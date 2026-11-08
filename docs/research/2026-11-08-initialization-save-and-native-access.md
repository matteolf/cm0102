# Historical placeholders, startup attributes, save links and squad access

Historical intake preserved hundreds of thousands of staff placeholders through
trimming. Original 0x535a80 subsequently treated each as a person. The complete
translated initializer test, with deterministic doubles for external game
services, observes two name-generator and twenty random calls for one otherwise
empty marked row. Those calls also move the global random stream used by later
initialization. Skipping these rows therefore concerns both startup cost and
initialization consistency, not just a screen's refresh time.

The trim keep-path 0x525331 clears names and unused non-player backing links only
after original extra-NPC generation has run. The new guard at 0x535ba7 skips only
kind-6, marker-bd, unattached rows without player or non-player data and joins the
original counter increment at 0x538971. Actual staff retain the original code.
Names become null pointers, not -2 sentinels, so they remain safe to serialize.
Do not clear backing rows earlier in historical_capacity_tag: original NPC
generation may still use them. Existing saves get the same unused-NPC link
cleanup before save_database starts its pointer-to-ID conversion.

Database.cpp line 6424 is the non-player reference bounds check at 0x53299a,
reported at 0x5329e0. The original pointer/ID blocks reproduce that exact error
when a dormant placeholder retains a backing record with an invalid ID. The
cleanup removes the irrelevant link; real staff are preserved and other invalid
links still report the original error. This isolates a reproducible case, not a
complete successful save/load run on the user's unavailable game database.

There is a separate import format bug. The archived 70-byte player rows contain
absolute attributes. After original regen, intake recopied them over live
relative attributes and only ran the later normalization. It also restored zero
unknown attributes over initialized ones. The corrected path resolves missing
skills through the original regen (and original rating conversion), preserves
absent positions, and encodes the 18 relative fields with the same arithmetic as
0x5389b8..0x538a68 before the original normalization. 4,000 comparisons across
CA 1..200 and attribute values 1..20 match the actual startup instruction block.
The main-branch starting-player snapshot is now refreshed immediately after
original 0x535a80 returns at 0x828899. The final creation restore therefore uses
initialized, CA-relative bytes and resolved unknown values, rather than copying
raw database bytes over them. The initial file-load restore still precedes
initialization. Save loads and later development never capture this snapshot. A
read-only audit logs Samuel, Delvecchio/Del Vecchio and Tsigalko after original
initialization and after intake, including database selection, CA, PA and encoded
bytes. It consumes no random values and writes no guest memory. Specific reported
starting-database values remain unverified without the user's data and numbers.

The original manager drop-down gets enabled Under entries directly after
Reserves (widget call 0x75ebb7) plus Coach assignments and Scout assignments. It reuses native popup
arguments and colours. These open the dedicated native-widget squad/assignment
screens, not additional original binary club records. The squad table adds
ascending/descending Name, Age, Position and Squad headers and an All squads view.
Coach assignments support all coaches, their five categories and their squad.
Coaching squad keys use a separate high-bit namespace in the existing versioned
save suffix, independent of a player/coach's playing assignment. Youth match-team
initialization selects an assigned coach rather than always using the senior
manager. Native menu permissions, enabled-category checks and save roundtrips
have tests; coach effects execute original training formulas through 1,000 staff.

Limits: the original squad/reserve layouts have not all been reimplemented for
Under screens. Current main's independent scout assignments and native processing
up to 124 scouts are integrated; see 2026-11-07-expanded-scouts.md. Full Windows gameplay, complete save
archive roundtrips and full-database load timings require the installed game/data.
