Gold Edition startup artwork

packaging/assets/gold-startup.png is the generated master artwork. gold-startup.rgn is produced with tools/release/make_intro_logo.py: 520x520 RGB565 and 46 colours, matching the original intro allocation/fade format. Windows installers overwrite game/Data/logo.rgn and remove game/Data/bosman_logo.rgn, whose file redirection would otherwise override the new first image. This replaces the first intro image without adding an extra intro step.

Player histories diagnostics and dormant capacity

Original create_game calls PlayerStats constructor 0x7bfd50 at 0x828ebb. The constructor processes every person in the language loop 0x7c00fe..0x7c0271, trying languages 1 through 64 (0x7c016c). 0x7c025d advances to the next person. A checked instruction override skips only tagged, unadmitted historical reserve (type 6, marker 0xbd, no club/player pointer). These are capacity, not living staff. Active people retain original processing. The helper logs progress every 8192 records; the constructor wrapper logs elapsed time. Skipping the dormant pass avoids useless language lookups and language-list insertions/sorts. Actual wall-clock improvement still requires a full database run on Windows.

The regression test tests dormant/active classification and wrapper return/stack behavior. The translator validates the original instruction mnemonic and the Windows build validates the patched jump target. No player attributes or career records are altered by this optimization.
