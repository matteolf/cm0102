# Experimental extended-roster update

The Windows setup workflow builds the modified game and packages
`Gold-Rose-Attributi-2.0-Setup.exe` as an Actions artifact named
`gold-rose-attributi-2.0-setup`. It never publishes a release. A successful
build is required before an installer is available.

This is an **update for an existing complete Gold Edition installation**.
Select its installation folder. The setup checks for the Gold Edition
executable, `game/cm0102.exe` and `game/Data/club.dat`, backs up the previous
executable with the suffix `.before-roster-update`, and replaces the Gold
Edition executable. It also installs season database `3.9.68.zip`. It does
not bundle or replace the game data, other season databases, settings or saved
games. It leaves the existing `game/Data/bosman_logo.rgn` untouched because
the source logo artwork is distributed separately from the Git repository.
It cannot install into the original Windows CM 01/02 folder by itself.

The source changes replace playing-club admission, join/leave slot storage,
the squad list builder and the assistant picker with dynamic roster paths.
National selections and competition registration keep their own rules.
Loan membership is reconstructed for both the parent and borrowing club from
legacy cache slots, active staff links and main/loan contract records.

Testing includes translated original join/leave routines for 1000 players,
assistant selection among 5000 candidates, list-builder fixtures and the original
staff record serializer for up to 1000 records. Serializer transport calls are
test doubles; those tests do not prove complete save/load, compression or a
played match. Full gameplay validation remains outstanding.

The original match selector still uses a 50-player working set. Selected players
are promoted into that cache; all remaining roster members stay in the dynamic
vector. The AI match selection and other legacy readers still need a complete
gameplay audit. The original graphical list uses a signed 16-bit row count:
more than 32767 displayed rows fail explicitly instead of corrupting memory.
This is not a promise of unlimited storage or identical AI behaviour.

Keep separate copies of saves used for experiments. Loading an extended-roster
save in an older Bosman build has not been validated. To restore the previous
program, close the game and replace the installed executable with its backup.
