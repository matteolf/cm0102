# CM 01/02 Gold Edition 3.1

![Championship Manager 01/02 Gold Edition](site/assets/gold-edition.png)

**Gold Edition 3.1 brings season-specific databases and competition rules, a worldwide league selector, historical careers, the Tuscan football pyramid, expanded club management and player import tools into one complete offline installation.**

You can revisit 2001/02 with the classic database, take over a club in a later season, explore the early years of football or try to climb the Italian pyramid from a provincial division. Start by choosing your season and database, selecting your leagues and deciding whether competition rules should evolve over the course of your career.

## Download and installation

Use the complete 3.1 package for a fresh installation or an update. The older standalone installers are listed in the archive for historical reference.

**[Download CM 01/02 Gold Edition 3.1 — Complete Offline ZIP for Windows x64](https://github.com/matteolf/cm0102/archive/refs/tags/v3.1.0-offline-r2.zip)**

1. Download and extract the **entire ZIP**.
2. Keep the **`installer-data`** folder next to **`Setup.exe`**.
3. Run **`Setup.exe`**. For an update, close the game and player preparation tool first, then select your existing Gold Edition folder.
4. Launch the game and start a **new career** to use the updated starting squads, club records and historical affiliations.

The package includes the game, season databases, pictures, sounds, tactics and player preparation tool. Installation works offline after the ZIP has been extracted. The Tuscany 2026/27 database and the Italy–Uruguay early football data are both included.

[Release notes](docs/release/gold-3.1.md) · [Installer archive](downloads/ARCHIVIO.md)

## Support Gold Edition

If you’d like to support development, database research and testing, you can buy me a coffee. Donations are optional.

[![Buy me a coffee](site/assets/buy-me-a-coffee.svg)](https://buymeacoffee.com/cm0102gold)

## 1. Seasons, databases and starting dates

- **25 bundled season databases from 2001/02 through 2025/26.** Choose a season in the setup screen and its database unpacks on first use.
- **Classic databases.** The original 3.9.60 data, the 3.9.65 update and the official 3.9.68 data are available for the original era.
- **Later-season snapshots.** The collection includes CM 01/02 Update Team databases and the Gold Edition Summer 2002, Summer 2004 and Summer 2006 databases.
- **Custom databases.** Add a database folder to `Databases`, select it in setup and choose the season whose rules it should use.
- **Manual or automatic start dates.** Use the automatic route for the selected season or choose a specific day and month within its starting year.

The starting date affects player eligibility, available historical affiliations and documented career endings. Database snapshots have their own starting squads. For example, using the Tuscany 2026/27 database with an earlier start date still gives you the 2026/27 lineups.

## 2. Worldwide league selection and evolving competition rules

The new-career selector groups **227 nations and territories** across **six geographical continents**. You can expand several groups, make your selections and collapse the groups while keeping those selections. The regional system includes **200 first divisions** selectable across supported start years from **1900 to 2998**. Available tiers and historical coverage vary by nation and database. Some regional competitions use a generic calendar.

**Changing Rules** lets supported competitions and regulations evolve as your career progresses. Switch the option off to keep the rules of your chosen starting season. The choice is stored with the career.

- **Domestic leagues and cups** can change division sizes, splits, promotion and relegation places, play-offs, cup replays, the number of legs and super-cup formats.
- **Squad and transfer regulations** can change substitution limits, bench sizes, foreign-player rules, work permits and transfer windows, including supported post-Brexit changes.
- **European club competitions** cover formats such as the early Champions League with two group stages, UEFA Cup groups, the Intertoto Cup, the arrival of the Europa League and Conference League, the removal of away goals and the modern 36-club league phases.
- **International football** includes supported formats for the UEFA and CONCACAF Nations Leagues, expanded continental tournaments, the winter 2022 World Cup and the 48-team 2026 World Cup with its qualifying changes.

## 3. Tuscany 2026/27 and the Italian football pyramid

Enable **Italy** when creating a career. The Italian pyramid includes the Tuscan divisions with the database selected for that career. The regional groups use the 2026/27 catalogue as their starting point. Clubs already assigned to a professional or custom division keep that assignment for the selected start season.

The senior catalogue covers **45 groups**, including all nine Serie D groups and the Tuscan levels below them.

| Level | Groups in the catalogue |
|---|---:|
| Serie D | 9 |
| Eccellenza Toscana | 2 |
| Promozione Toscana | 3 |
| Prima Categoria Toscana | 6 |
| Seconda Categoria Toscana | 11 |
| Terza Categoria | 14 across all ten Tuscan provinces |

A club starting in Terza Categoria can move through Seconda, Prima, Promozione and Eccellenza towards Serie D. The regional system includes **promotion, relegation, play-offs and play-outs**. The Serie D–Serie C exchange uses dedicated rules when the required groups and season results are available.

The regional calendar uses a generic home-and-away format. Pistoia’s youth catalogue records club and team entries from grassroots ages through Juniores. Standalone Pistoia youth and provincial cup calendars remain in development. [Tuscan divisions and rules](packaging/lower-leagues/italy/README.md)

## 4. Historical worlds, player careers and scouting data

The complete package includes five historical database snapshots, **1965/66, 1970/71, 1984/85, 1993/94 and 1998/99**, plus a wider historical club and player catalogue.

- **Italy–Uruguay 1900–1910.** Early football players, clubs and career data are included. The updated package adds **467 career intervals** to the main timeline. The installation check confirmed that career records for all **656 covered identities** were retained.
- **Club history and name matching.** Documented founding and dissolution dates help determine when supported clubs appear. Name aliases help resolve clubs recorded differently across databases.
- **Historical affiliations.** Players can start at their documented clubs where the identity, date and club record can be resolved.
- **Career endings.** Documented retirements and last-playing-year evidence inform who is available at a historical start date. Once the save is underway, the game drives transfers, development and results.
- **Historical intake.** Eligible players can enter at the start of a career, with eligible players prioritised before future intake uses the available slots. Younger players can become eligible later.
- **Scouting and academy records.** The package includes sourced first-team and academy research, including Tuscany and selected Barcelona youth profiles. Source-based ratings are editorial estimates where official CM ratings are unavailable.
- **Catalogue repair.** Recognised reserve, duplicate and subsidiary club records can be consolidated under their parent clubs. Supported independent B teams stay distinct.

## 5. Club management, youth squads and training

- **Club Teams through the Assistant.** View the first team, reserves and supported Under 20, Under 18, Under 16 and Under 14 squads, with direct access to player profiles.
- **Squad assignments.** Move eligible players between squads at your own club. Players can progress into older age groups as they age out.
- **Youth tactics and calendars.** Supported youth screens have separate selections, tactics and calendars. Match availability depends on the club, category, competition and eligible players.
- **Youth-only clubs.** Supported Italian clubs can use academy categories from **U6 through Juniores**, with age-based progression, annual contracts and configurable provincial or regional Juniores profiles. The youngest categories have squad and training features. Small-sided matches remain outside the current implementation.
- **Best XI and squad depth.** See the leading choice and alternatives at each position on a tactical pitch, with availability indicators for injuries, international duty and other restrictions.
- **Coaching and scouting.** Manage additional coaching assignments and expanded scouting slots through the Assistant. Scouts can keep individual saved assignments and searches.
- **Transfer and loan offers.** Offer a player to other clubs from the player menu. Clubs assess interest and finances through the game’s negotiation system.

## 6. Player import, reports and CSV corrections

Open **Import Players** to launch the player preparation tool. It imports supported database ZIPs into a persistent local catalogue and reports records that need attention.

- The right-hand panel separates **fully imported ZIPs** from **partial or rejected ZIPs**.
- **Open import reports** opens the folder containing the detailed report and **`correzioni.csv`**.
- Check the report for the source archive, why a record was flagged and what you can correct.
- After editing the file, choose **Re-import corrections CSV**. The tool validates the input before publishing the updated catalogue.
- The wider CSV export and import workflow supports catalogue editing. Archive checks, duplicate detection and persistent local corrections help when importing several versions of a database.

Catalogue changes apply when preparing a **new career**. A running save keeps the player records already created in that career. [Player import and recovery guide](docs/player-import-recovery.md)

## 7. Interface, match controls and quality-of-life features

- **New Gold Edition artwork**, including the introduction.
- **Desktop, Widescreen and Classic display modes**, with fullscreen or windowed play, sharp scaling and support for high-DPI Windows displays.
- **Three-column squad views**, clearer indicators for condition and foreign-player limits, and expanded player attribute displays.
- **Player comparison and role tools**, plus optional hidden-attribute searches, current and potential ability displays, and regen-origin information.
- **Configurable commentary speed and match columns.**
- **Keyboard shortcuts, Space to Continue, clickable names and faster day processing.**
- **Save-folder selection and automatic save backups.**
- **Optional Starter Kit settings** covering areas such as substitutions, work permits, player loading, private bids, youth offers and unprotected contracts.

## Suggested first saves

- **Classic CM:** Choose **2001/02**, select an official database and decide whether you want the rules to evolve.
- **Modern career:** Choose a later season from the bundled databases and use the continent selector to build your league setup.
- **Road to Serie D:** Enable Italy and start with a Terza Categoria club.
- **Historical career:** Pick an early starting year and explore the available club records, historical affiliations and player intake.

## Feedback and credits

If you find a problem, please share the **Gold Edition version, database, starting date, selected leagues and Changing Rules setting**. Say whether it happened in a new career or after loading a save. For competition or promotion issues, include the competition name and in-game date. For import issues, include the affected ZIP name and the relevant report entry.

Gold Edition is an unofficial fan project. Credit goes to the original Championship Manager developers, the CM 01/02 Update Team and the researchers and contributors whose work supports the databases and competition rules.

[Report an issue](https://github.com/matteolf/cm0102/issues) · [Player data packages for future builds](packaging/player-data/README.md)
