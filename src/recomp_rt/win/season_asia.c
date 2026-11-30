#include "season_domestic_catalog.h"
#include "../host.h"

/* Australia, Japan and South Korea use the native competition creators. */
static const SeasonDomesticLeague leagues[] = {
    {"Afghanistan", "AFG", "AFG", "Afghanistan Champions League", {"Attack Energy", "Abu Muslim Farah", "Sarsabz Yashlar", "Adalat Farah"}},
    {"Bahrain", "BHR", "BHR", "Bahraini Premier League", {0}},
    {"Bangladesh", "BAN", "BGD", "Bangladesh Premier League", {0}},
    {"Bhutan", "BHU", "BHU", "Bhutan Premier League", {"Paro FC", "Thimphu City", "Transport United", "RTC FC", "Samtse FC", "Phuentsholing Heroes"}},
    {"Brunei Darussalam", "BRU", "BRU", "Brunei Super League", {"Kasuka FC", "Indera SC", "MS ABDB", "Wijaya FC", "Kota Ranger", "Setia Perdana"}},
    {"Cambodia", "CAM", "CAM", "Cambodian Premier League", {0}},
    {"China PR", "CHN", "CHN", "Chinese Super League", {0}},
    {"Chinese Taipei", "TPE", "TPE", "Taiwan Football Premier League", {"Taiwan Steel", "Taipower", "Taipei Tatung", "Hang Yuen", "Taichung Futuro", "AC Taipei"}},
    {"Guam", "GUM", "GUA", "Guam Soccer League", {"Guam Shipyard", "Rovers FC", "Quality Distributors", "Sidekicks SC", "NAPA Rovers", "Bank of Guam Strykers"}},
    {"Hong Kong", "HKG", "HKG", "Hong Kong Premier League", {0}},
    {"India", "IND", "IND", "Indian Super League", {0}},
    {"Indonesia", "IDN", "IDN", "Indonesian Liga 1", {0}},
    {"Iran", "IRN", "IRN", "Persian Gulf Pro League", {0}},
    {"Iraq", "IRQ", "IRQ", "Iraq Stars League", {0}},
    {"Jordan", "JOR", "JOR", "Jordanian Pro League", {0}},
    {"Kuwait", "KUW", "KUW", "Kuwait Premier League", {0}},
    {"Kyrgyzstan", "KGZ", "KGZ", "Kyrgyz Premier League", {0}},
    {"Laos", "LAO", "LAO", "Lao League 1", {"Young Elephants", "Ezra FC", "Master 7", "Champasak United", "Lao Army", "Luang Prabang"}},
    {"Lebanon", "LBN", "LIB", "Lebanese Premier League", {0}},
    {"Macau", "MAC", "MAC", "Macau Liga de Elite", {"Chao Pak Kei", "Benfica de Macau", "Monte Carlo", "Sporting de Macau", "Hang Sai", "Cheng Fung"}},
    {"Malaysia", "MAS", "MYS", "Malaysia Super League", {0}},
    {"Maldives", "MDV", "MDV", "Dhivehi Premier League", {0}},
    {"Mongolia", "MNG", "MGL", "Mongolian Premier League", {"FC Ulaanbaatar", "Khangarid", "Erchim", "SP Falcons", "Deren FC", "Khoromkhon"}},
    {"Myanmar", "MYA", "MMR", "Myanmar National League", {0}},
    {"Nepal", "NEP", "NPL", "Nepal Martyrs Memorial A-Division", {0}},
    {"Northern Mariana Islands", "NMI", "NMI", "Northern Mariana Islands M-League", {"MP United", "Paire FC", "TanHoldings FC", "Kanoa FC", "Shirley FC", "Hana FC"}},
    {"North Korea", "PRK", "PRK", "DPR Korea Premier Football League", {0}},
    {"Oman", "OMA", "OMN", "Oman Professional League", {0}},
    {"Pakistan", "PAK", "PAK", "Pakistan Premier League", {0}},
    {"Palestine", "PLE", "PAL", "West Bank Premier League", {"Hilal Al-Quds", "Markaz Balata", "Jabal Al-Mukaber", "Shabab Al-Khalil", "Shabab Al-Dhahiriya", "Thaqafi Tulkarm"}},
    {"Philippines", "PHI", "PHI", "Philippines Football League", {0}},
    {"Qatar", "QAT", "QAT", "Qatar Stars League", {0}},
    {"Saudi Arabia", "KSA", "KSA", "Saudi Pro League", {0}},
    {"Singapore", "SGP", "SIN", "Singapore Premier League", {0}},
    {"Sri Lanka", "SRI", "SRI", "Sri Lanka Super League", {0}},
    {"Syria", "SYR", "SYR", "Syrian Premier League", {0}},
    {"Tajikistan", "TJK", "TJK", "Tajikistan Higher League", {0}},
    {"Thailand", "THA", "THA", "Thai League 1", {0}},
    {"Timor-Leste", "TLS", "TLS", "Liga Futebol Amadora Primeira Divisao", {"Lalenok United", "Boavista Timor Leste", "AD Dili Leste", "SLB Laulara", "Karketu Dili", "Sporting Clube de Timor"}},
    {"Turkmenistan", "TKM", "TKM", "Turkmenistan Yokary Liga", {0}},
    {"United Arab Emirates", "UAE", "UAE", "UAE Pro League", {0}},
    {"Uzbekistan", "UZB", "UZB", "Uzbekistan Super League", {0}},
    {"Vietnam", "VIE", "VNM", "Vietnam V.League 1", {0}},
    {"Yemen", "YEM", "YEM", "Yemen First Division", {0}},
};

#ifndef GOLD_BUNDLED_COMPETITIONS
static int has_update_backup(const char *program, const char *update)
{
    char backup[1840];
    HostStat info;
    int length = snprintf(backup, sizeof backup, "%s.before-%s", program, update);
    return length >= 0 && (size_t)length < sizeof backup &&
        !host_stat(backup, &info) && !info.is_dir;
}

#endif

unsigned season_installed_updates(void)
{
    const unsigned legacy = SEASON_UPDATE_AFRICA | SEASON_UPDATE_OCEANIA;
    const unsigned regional = SEASON_UPDATE_ASIA | SEASON_UPDATE_EUROPE |
        SEASON_UPDATE_SOUTH_AMERICA | SEASON_UPDATE_NORTH_AMERICA;
    const unsigned all_leagues = legacy | regional;
#ifdef GOLD_BUNDLED_COMPETITIONS
    return all_leagues | SEASON_UPDATE_CUP_FORMATS;
#else
    char program[1800];
    if (!host_program_path(program, sizeof program)) return all_leagues | SEASON_UPDATE_CUP_FORMATS;
    unsigned updates = 0;
    if (has_update_backup(program, "asia")) updates |= SEASON_UPDATE_ASIA;
    if (has_update_backup(program, "europe")) updates |= SEASON_UPDATE_EUROPE;
    if (has_update_backup(program, "south-america")) updates |= SEASON_UPDATE_SOUTH_AMERICA;
    if (has_update_backup(program, "north-america")) updates |= SEASON_UPDATE_NORTH_AMERICA;
    if (has_update_backup(program, "cup-formats")) updates |= SEASON_UPDATE_CUP_FORMATS;
    if (has_update_backup(program, "world-leagues"))
        return all_leagues | (updates & SEASON_UPDATE_CUP_FORMATS);
    if (!updates) return all_leagues | SEASON_UPDATE_CUP_FORMATS; /* source or portable build */
    if (has_update_backup(program, "africa")) return updates | legacy;
    if (has_update_backup(program, "oceania")) updates |= SEASON_UPDATE_OCEANIA;
    return updates;
#endif
}

#include "season_domestic_catalogs.inc"

SeasonDomesticCatalog season_domestic_catalog(unsigned index)
{
    switch (index) {
    case 0: {
        size_t count;
        const SeasonDomesticLeague *list = season_africa_leagues(&count);
        return (SeasonDomesticCatalog){SEASON_UPDATE_AFRICA, "Africa", "Senegal", "SEN", list, count};
    }
    case 1:
        return (SeasonDomesticCatalog){SEASON_UPDATE_ASIA, "Asia", "Japan", "JPN", leagues, sizeof leagues / sizeof *leagues};
    case 2:
        return (SeasonDomesticCatalog){SEASON_UPDATE_EUROPE, "Europe", "England", "ENG",
            europe_leagues, sizeof europe_leagues / sizeof *europe_leagues};
    case 3:
        return (SeasonDomesticCatalog){SEASON_UPDATE_SOUTH_AMERICA, "South America", "Argentina", "ARG",
            south_america_leagues, sizeof south_america_leagues / sizeof *south_america_leagues};
    case 4:
        return (SeasonDomesticCatalog){SEASON_UPDATE_NORTH_AMERICA, "North America", "Mexico", "MEX",
            north_america_leagues, sizeof north_america_leagues / sizeof *north_america_leagues};
    case 5:
        return (SeasonDomesticCatalog){SEASON_UPDATE_AFRICA, "South Africa", "Senegal", "SEN",
            south_africa_league, sizeof south_africa_league / sizeof *south_africa_league};
    default:
        return (SeasonDomesticCatalog){0};
    }
}
