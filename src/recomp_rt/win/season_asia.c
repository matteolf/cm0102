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

const SeasonDomesticLeague *season_asia_leagues(size_t *count)
{
    *count = sizeof leagues / sizeof *leagues;
    return leagues;
}

static int has_update_backup(const char *program, const char *update)
{
    char backup[1840];
    HostStat info;
    int length = snprintf(backup, sizeof backup, "%s.before-%s", program, update);
    return length >= 0 && (size_t)length < sizeof backup &&
        !host_stat(backup, &info) && !info.is_dir;
}

unsigned season_previous_domestic_updates(void)
{
    const unsigned both = SEASON_UPDATE_AFRICA | SEASON_UPDATE_OCEANIA;
    char program[1800];
    /* Source builds keep the previous catalogs. The Asia installer always
     * backs up its target, and the earlier Africa installer included Oceania. */
    if (!host_program_path(program, sizeof program) || !has_update_backup(program, "asia"))
        return both;
    if (has_update_backup(program, "africa")) return both;
    return has_update_backup(program, "oceania") ? SEASON_UPDATE_OCEANIA : 0;
}
