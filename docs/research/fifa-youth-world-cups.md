# FIFA youth World Cup competitions and historical players

Research opened 8 December 2026. Scope: the men's FIFA U-17 World Cup and
FIFA U-20 World Cup. This is a research specification, not a claim that the
Gold game currently simulates these national tournaments.

## Competition identity and name history

| Competition | Historical identity | Name in use | Change point |
|---|---|---|---|
| U-17 | Began in 1985 as the FIFA U-16 World Championship; age limit raised in 1991 | U-16 / U-17 FIFA tournament | The exact contemporary display-name transition by edition is pending source verification |
| U-20 | Began in 1977 as the FIFA World Youth Championship | FIFA youth world tournament | The exact contemporary display-name transition by edition is pending source verification |

Keep stable competition identifiers (`fifa_u17_world_cup`,
`fifa_u20_world_cup`) separate from display names so renames do not split the
competition's history. Do not assign year ranges to a display name until the
change date has been checked against contemporary FIFA regulations or archives.

## U-17 editions

The U-17 tournament was biennial from its 1985 start through 2019. It was not
held in 2021; it resumed in 2023 and became annual from 2025, with a 48-team
final tournament. Thus, the 2025 edition has 48 entrants; 24 is not the current
format. These change points should be attached to their official FIFA
regulations when the external archive is reachable. Edition/year, age-limit
wording and format must be stored per edition, not projected backwards or
forwards.

FIFA/archive or independently sourced checks required before entering each
edition's dates, host, finalists, winner and format. The examples provided in
the task contain historical and format inconsistencies, so they are not treated
as evidence. In particular, never infer a winner from a finalist or vice versa.

## Historical player research

For every player, retain the edition, national team, roster status (named in
final squad versus match appearance), date of birth and its precision, playing
position, contemporary club if published, and source URLs. Do not equate an
academy registration or a later senior career with a World Cup squad selection.
Only add a player to the intake bundle after identity and birth date are
deduplicated against both the existing catalogue and native staff records.
Unknown facts remain held for review.

The current youth-academy catalogue has 141 people drawn from published youth
club rosters and federation call-ups; none of its observations currently
identifies an U-17 or U-20 FIFA World Cup. They cannot be counted as tournament
players based on current evidence. The 1900–1999 missing-player pipeline already
supports sourced, dated observations and catalogue-wide deduplication; new
edition research should feed that pipeline once its source rows are verified.

## Source and implementation status

The research shell could not retrieve external pages during this pass (network
proxy returned HTTP 403). No roster rows, unverified winners or exact rename
dates have therefore been added. The adult international-season engine documents the native World
Cup machinery, but it does not yet provide an Under-17 or Under-20 competition
object, qualification schedule, squad age selection, or historical youth
honours. Those features need a separate implementation and database-format
review before these competitions can be advertised as playable.

Future edition data should be appended only after the actual tournament has
been played and authoritative results and format are published. Future hosts,
dates and format changes may be recorded when officially awarded or announced,
but must remain distinct from completed-edition results.
