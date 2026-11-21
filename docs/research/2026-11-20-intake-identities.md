# Gold 2.13: catalog identity, profile trends and intake news

The importer resolves logical club/nation IDs using sorted ID-to-row tables;
physical position is not assumed. Every recovered source row is checked against
all staff/DOB IDs in source_values. Repacked container hashes do not replace the
original provenance SHA. Original records and source IDs remain in the catalog.

Name variants require identical complete DOB, nationality and initial club.
Doubled letters and optional middle given names use pairwise compatibility:
John Paul and John Peter cannot merge transitively through John. Ambiguous groups
and manual decisions are preserved. Distinct full-name homonyms can receive a
DOB/nationality-qualified identity. Mononyms recovered from common_names.dat
use a qualified identity too. Known aliases are constrained to verified DOB and
country (Sarr, Marzorati, Messi and Lamine Yamal).

The installer uses the previous immutable distributed generation as a three-way
reference. Unchanged distributed corrections can advance; local edits, exclusions
and deletions remain protected. Missing/corrupt reference uses conservative
protection. Only validated generation filenames are pruned, after synchronization.
CSV copies, settings, saved games and personal files are not pruned.

## Native PE evidence (original 3.9.68)

* 0x5431e0 reads displayed player attributes (staff, attribute index). Profile
  arrows use this read-only getter. The old training path at 0x8b37c0 invokes
  adjustment at 0x8b2be0; it must not be applied/reverted merely to draw a profile.
* 0x785670 classifies native news types 5000–5999 as Messages. Custom intake
  type 0x16f0 uses this category and the normal inbox renderer hooks.
* 0x77bbe0 constructs NewsItem; 0x785790 writes its 50 slots at +5+4*k.
* 0x785d40 delivers an item directly to the selected human manager. Human
  managers occupy the final 16 staff slots; no global news broadcast is used.
* 0x4afa40 clears native Text, 0x4ae770 appends text, 0x4ae8a0 appends its native
  clickable staff link using action 0x7d7. A changed/reused identity loses its link.

Trend history contains up to 31 daily samples for a rolling 30-day comparison,
uses raw-player caching, and seeds players belonging to human-managed clubs.
It never changes player attributes. It is bounded to 8192 identities, expires
unwatched histories and persists in a versioned checksummed optional GOLDTRND
save suffix. Old saves need no migration; corrupt suffixes are rejected.
There is no way to reconstruct a month of history absent from an old save.

## Source-backed corrections

The review CSV has 3271 source rows (one is an archive diagnostic, not a person).
Use audit_remaining_sources.py for raw tuple/career evidence,
repair_remaining_csv.py for proposals and repair_initial_clubs.py to preserve
earlier valid careers instead of substituting a later snapshot's current club.
The native CSV transaction remains the final validator. No action column is
required in the 21-column corrections CSV.

Verified spellings/dates: [Sarr](https://en.wikipedia.org/wiki/Mohamed_Sarr),
[Marzorati](https://en.wikipedia.org/wiki/Lino_Marzorati),
[Txus Alba](https://en.wikipedia.org/wiki/Txus_Alba),
[Nano Rivas](https://www.transfermarkt.com/nano-rivas/profil/trainer/53764),
[Rochina](https://en.wikipedia.org/wiki/Rub%C3%A9n_Rochina),
[Mika Mármol](https://players.fcbarcelona.com/en/player/2883-mika-marmol-mika-marmol-medina),
[Milton Tembo](https://datencenter.dfb.de/en/data-center/people/milton-tembo/player).
The original birth-day and source IDs are retained even after a verified date
correction. Barcelona A/B/C/reserves unify to F.C. Barcelona per user decision.
Freddy Adu is already present (1989-06-03, United States).

Historical pre-2001 mode, retirement boundaries and historical non-player staff
are a separate pending change. Gold 2.13 retains the existing birth minimum.
The uploaded 1971 data is not embedded by this release.

The obsolete experimental roster/import GitHub Actions packaging workflows are
retired. They still targeted the old 1.0.0 updater and would rerun a costly,
incorrect build on this PR despite the locally built final installer. The Site
workflow is unrelated and retained. Reproduce the release locally with the
MinGW CMake build, assemble_ready.py and gold-2.13-intake-identities.nsi.
