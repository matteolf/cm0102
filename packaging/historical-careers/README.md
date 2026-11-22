# Prepared career timeline (Gold 2.20)

The installer writes the prepared `careers.tsv` into `game/HistoricalCareers`.
The game reads it only for a new career; it does not scan source archives or
apply real-life transfers to a saved game. Before native contract initialization,
the player, the club roster and the joined date are updated together. Imported
people added afterwards use the same dated club choice.

`careers.tsv.zip` is repository transport compression. Unpack it outside game
startup before building the installer:

```
python -m zipfile -e packaging/historical-careers/careers.tsv.zip packaging/historical-careers
```

The ordinary CM01/02 staff-history year labels the **start** of a season.
Blindly treating every label as a season ending moved Zidane to Juventus in
1995 and Shevchenko to Milan in 1998. Some edited historical careers instead
contain ending-year labels: Van Basten's Milan row labeled 1988 has the eleven
appearances and three goals of 1987/88. Therefore there is no safe blanket
minus-one correction. The builder preserves native season starts and lets
revision-pinned biography intervals override inconsistent histories throughout
their documented period. This applies to every supplied biography, not to a
hard-coded runtime list of players.

Country/year calendar policies also account for changes such as the Danish,
Swedish, Norwegian, Irish, Japanese, Argentine and Uruguayan season calendars.
Where a source gives only years, January/July boundaries are estimates, **not
verified transfer days**. Conflicting source seasons remain marked as held in
the manifest; the tool does not invent an exact date or a missing club country.

The source archives and their birth/career shifts are listed with SHA-256 in
`manifest.json`. `biographies.json` pins additional public biography revisions;
the prior 95 biographies and the 1,000 new profiles also supply career facts.
No corrections/errors CSV is generated or reopened.
