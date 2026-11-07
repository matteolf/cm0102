Gold Edition startup artwork

packaging/assets/gold-startup.png is the generated master. Generate gold-startup.rgn with tools/release/make_intro_logo.py using the optional 256-colour argument. It retains the original 520x520 RGB565 intro format with a richer palette for the artwork; the converter still defaults to 46 colours for legacy release jobs. Windows installers overwrite game/Data/logo.rgn and remove game/Data/bosman_logo.rgn, whose redirection would otherwise override the new first picture. This replaces the first intro without adding another step.

Player histories diagnostics and dormant capacity

Original create_game calls PlayerStats constructor 0x7bfd50 at 0x828ebb. It processes each person in the language loop 0x7c00fe..0x7c0271, trying languages 1 through 64 (0x7c016c). The next-person label is 0x7c025d. A checked instruction override skips only tagged dormant historical capacity (type 6, marker 0xbd, no club/player pointer). Active people retain original processing. Progress appears every 8192 records and the constructor wrapper reports elapsed time. This avoids useless language lookups and list insertions/sorts for empty capacity. Actual speed improvement requires a full database run on Windows.

The regression test checks dormant/active classification and wrapper return/stack behavior. Translation checks the original instruction mnemonic; compilation validates the jump target. No player attributes or career records are changed.
