# Player histories: dormant historical slots

The constructor at 0x7bfd50 iterates languages 1–64 for every staff row (0x7c0108..0x7c0172). get_native_language_points (0x7c6930) returns zero immediately when staff +0x1a is null.

For an empty historical slot only (type 6, marker 0xbd, no nationality, club or player record), begin at language 64. Retain the final iteration so the original register values and stack scratch writes remain intact. Other staff rows retain all 64 iterations. This changes neither language records nor random-number calls.

353,271 dormant slots avoid 353,271 × 63 = 22,256,073 getter calls. This is a work-count reduction, not an in-game timing measurement. Repeated language-table sorts for active staff remain unchanged.

Validation: tests/recomp/test_dormant_languages.py compiles the actual generated language loop and getter. 256 cases compare the original and patched paths, checking every integer register and the entire synthetic guest memory (including the stack). Cases include every byte value of the threshold field and exclusion by type, marker, club or player record; a separate check excludes rows with a nationality. Dormant rows make one getter call instead of 64; excluded rows retain 64. No Windows gameplay timing was available in this environment.
