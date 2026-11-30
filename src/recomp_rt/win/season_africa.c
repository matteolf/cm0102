#include "win.h"
#include "season.h"
#include "season_domestic_catalog.h"
#include "season_comps.h"

/* The original Africa update. South Africa is appended separately to preserve
 * the league indices used by earlier regional updates. */
static const SeasonDomesticLeague leagues[] = {
    {"Algeria", "ALG", "ALG", "Algerian Ligue 1", {0}},
    {"Angola", "ANG", "AGO", "Girabola", {0}},
    {"Benin", "BEN", "BEN", "Benin Ligue Pro", {0}},
    {"Botswana", "BOT", "BWA", "Botswana Premier League", {0}},
    {"Burkina Faso", "BFA", "BFA", "Burkina Faso Ligue 1", {0}},
    {"Burundi", "BDI", "BSI", "Burundi Ligue A", {0}},
    {"Cameroon", "CMR", "CMR", "Cameroon Elite One", {0}},
    {"Cape Verde", "CPV", "CPV", "Cape Verde National Championship", {0}},
    {"Central African Republic", "CTA", "CTA", "Central African Republic Ligue 1", {"Red Star Bangui", "DFC8", "Sica Sport"}},
    {"Chad", "CHA", "CHD", "Chad National Championship", {"TP Elect-Sport", "Foullah Edifice", "AS PSI"}},
    {"Comoros", "COM", "COM", "Comoros Premier League", {"Volcan Club", "US Zilimadjou", "Ngaya Club", "Coin Nord", "Fomboni FC", "Belle Lumiere", "Djabal FC", "Atomic Ngome"}},
    {"Republic of the Congo", "CGO", "COG", "Congo Ligue 1", {0}},
    {"DR Congo", "COD", "DRC", "DR Congo Linafoot", {0}},
    {"Djibouti", "DJI", "DJI", "Djibouti Division 1", {"FC Dikhil", "Djibouti Telecom", "Police Nationale", "AS Arta Solar 7", "AS Port", "Club Damerjog", "Garde Republicaine", "AS Tadjourah"}},
    {"Egypt", "EGY", "EGY", "Egyptian Premier League", {0}},
    {"Equatorial Guinea", "EQG", "EQG", "Equatorial Guinea Primera Division", {0}},
    {"Eritrea", "ERI", "ERI", "Eritrean Premier League", {0}},
    {"Eswatini", "SWZ", "SWZ", "Eswatini Premier League", {0}},
    {"Ethiopia", "ETH", "ETH", "Ethiopian Premier League", {0}},
    {"Gabon", "GAB", "GAB", "Gabon National Foot 1", {0}},
    {"The Gambia", "GAM", "GMB", "Gambia First Division", {0}},
    {"Ghana", "GHA", "GHA", "Ghana Premier League", {0}},
    {"Guinea", "GUI", "GUI", "Guinea Ligue 1", {0}},
    {"Guinea-Bissau", "GNB", "GNB", "Guinea-Bissau Campeonato Nacional", {0}},
    {"Ivory Coast", "CIV", "CIV", "Ivory Coast Ligue 1", {0}},
    {"Kenya", "KEN", "KEN", "Kenyan Premier League", {0}},
    {"Lesotho", "LES", "LSO", "Lesotho Premier League", {0}},
    {"Liberia", "LBR", "LBR", "Liberia First Division", {0}},
    {"Libya", "LBY", "LBY", "Libyan Premier League", {0}},
    {"Madagascar", "MAD", "MDG", "Madagascar Pro League", {0}},
    {"Malawi", "MWI", "MWI", "Malawi Super League", {0}},
    {"Mali", "MLI", "MLI", "Mali Ligue 1", {0}},
    {"Mauritania", "MTN", "MTN", "Mauritania Super D1", {0}},
    {"Mauritius", "MRI", "MUS", "Mauritius Premier League", {0}},
    {"Morocco", "MAR", "MOR", "Morocco Botola Pro", {0}},
    {"Mozambique", "MOZ", "MOZ", "Mocambola", {0}},
    {"Namibia", "NAM", "NAM", "Namibia Premiership", {0}},
    {"Niger", "NIG", "NIG", "Niger Super Ligue", {0}},
    {"Nigeria", "NGA", "NGA", "Nigeria Premier Football League", {0}},
    {"Rwanda", "RWA", "RWA", "Rwanda Premier League", {0}},
    {"Sao Tome and Principe", "STP", "STP", "Sao Tome and Principe Championship", {0}},
    {"Senegal", "SEN", "SEN", "Senegal Ligue 1", {0}},
    {"Seychelles", "SEY", "SYC", "Seychelles Premier League", {0}},
    {"Sierra Leone", "SLE", "SLE", "Sierra Leone Premier League", {0}},
    {"Somalia", "SOM", "SOM", "Somali First Division", {"Mogadishu City Club", "Heegan FC", "Horseed SC", "Dekedda SC", "Elman FC", "Gaadiidka FC", "Raadsan FC", "Badbaado FC"}},
    {"South Sudan", "SSD", "SSD", "South Sudan Premier League", {"Jamus SC", "Kator FC", "Malakia SC", "Munuki FC", "Atlabara FC", "Wajuma FC", "Al Hilal Wau", "El Merreikh Bentiu"}},
    {"Sudan", "SDN", "SDN", "Sudan Premier League", {0}},
    {"Tanzania", "TAN", "TAN", "Tanzania Premier League", {"Azam FC", "Singida Black Stars", "KMC FC", "Coastal Union", "Dodoma Jiji FC", "Tabora United", "Namungo FC", "Tanzania Prisons"}},
    {"Togo", "TOG", "TGO", "Togo Championnat National", {0}},
    {"Tunisia", "TUN", "TUN", "Tunisia Ligue 1", {0}},
    {"Uganda", "UGA", "UGA", "Uganda Premier League", {0}},
    {"Zambia", "ZAM", "ZAM", "Zambia Super League", {0}},
    {"Zimbabwe", "ZIM", "ZIM", "Zimbabwe Premier Soccer League", {0}},
    {"Reunion", "REU", "REU", "Reunion Regional 1", {"JS Saint-Pierroise", "AS Saint-Louisienne", "JS Saint-Pauloise", "SS Jeanne d Arc", "AS Excelsior", "La Tamponnaise", "US Sainte-Marienne", "AS Sainte-Suzanne"}},
    {"Zanzibar", "ZAN", "ZAN", "Zanzibar Premier League", {"KMKM SC", "JKU SC", "Jamhuri SC", "Kipanga FC", "KVZ FC", "Mlandege FC", "Mafunzo FC", "Zimamoto FC"}},
};

const SeasonDomesticLeague *season_africa_leagues(size_t *count)
{
    *count = sizeof leagues / sizeof *leagues;
    return leagues;
}

void season_register_domestic_leagues(const SeasonDomesticCatalog *catalog)
{
    unsigned year = (unsigned)season_start_year();
    for (size_t i = 0; i < catalog->count; i++) {
        const SeasonDomesticLeague *league = &catalog->leagues[i];
        uint32_t record = season_comps_regional_record(league->name, league->nation,
                                                      league->code, league->legacy_code);
        if (!record) continue;
        uint32_t nation = rd32(g_mem, record + 0x5du);
        if (!nation) continue;

        uint32_t clubs[SEASON_DOMESTIC_MAX_CLUBS];
        unsigned count = (unsigned)season_domestic_clubs(record, nation, clubs);
        SeasonLeagueDay days[SEASON_DOMESTIC_MAX_DAYS];
        size_t rounds = season_domestic_italian_calendar(year, count, days, SEASON_DOMESTIC_MAX_DAYS);
        if (!rounds) continue;
        SeasonDomesticEntry entry = {
            .nation = nation, .record = record, .year = year, .meetings = 2, .weekday = -1,
            .region = catalog->update,
            .start = days[0], .end = days[rounds - 1], .update_day = SEASON_DOMESTIC_SUMMER_ROLLOVER
        };
        season_domestic_register(&entry);
    }
}
