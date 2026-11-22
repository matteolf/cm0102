# Historical integration checkpoint — superseded by Gold 2.16

This describes the earlier unfinished branch checkpoint. The integrated
release is documented in [Gold 2.16](../release/gold-2.16.md), with prepared
worlds under `packaging/historical-worlds` and an installer. The raw source
archives remain immutable under `packaging/historical-databases`.

The earlier raw 1970 setup failed at index.cpp 5809 because native keys and
physical source IDs differed. Prepared worlds now retain the original Gold
competition definitions and required keys and map people/clubs explicitly.
All five prepared worlds pass the native key audit. The year picker replaces
the old season/changing-rules row and retains saved changing-rules preferences.

The 1984 Steven Gerrard born in 1959, Scottish, at Rothes is a separate namesake
of Liverpool's Steven Gerrard. It must not receive the latter's DOB. Attilio
Maldera's playing career ends in 1979; 1987 belongs to Aldo Maldera. The
research fixes and sources are recorded with the prepared-world documentation.

Remaining coverage limits are explicit in the release notes: no complete
pre-1965 squad reconstruction, no inferred retirement from the last observation,
and 1,931 unverified Legends candidates still pending. No private save is shipped.
