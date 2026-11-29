#include "win.h"
#include "season.h"
#include "season_comps.h"
#include "season_oceania.h"
#include "season_domestic_catalog.h"

#define COMP_NATION 0x5du

/* RSSSF documents all matchdays and entrants for these two domestic
 * editions. The mounted database chooses the matching set of clubs. */
static size_t tuvalu_2021(unsigned year, SeasonLeagueDay *out, size_t capacity)
{
    (void)year;
    const SeasonLeagueDay days[] = {{6,2,0},{13,2,0},{20,2,0},{27,2,0},{3,3,0},{10,3,0},{17,3,0}};
    if (capacity < sizeof days / sizeof *days) return 0;
    memcpy(out, days, sizeof days);
    return sizeof days / sizeof *days;
}

static size_t tuvalu_2023(unsigned year, SeasonLeagueDay *out, size_t capacity)
{
    (void)year;
    const SeasonLeagueDay days[] = {{17,2,0},{25,2,0},{1,3,0},{8,3,0},{15,3,0}};
    if (capacity < sizeof days / sizeof *days) return 0;
    memcpy(out, days, sizeof days);
    return sizeof days / sizeof *days;
}

static size_t cook_2023(unsigned year, SeasonLeagueDay *out, size_t capacity)
{
    (void)year;
    const SeasonLeagueDay days[] = {
        {11,7,0},{18,7,0},{22,7,0},{2,8,0},{8,8,0},{15,8,0},{22,8,0},{29,8,0},
        {6,9,0},{13,9,0},{20,9,0},{27,9,0},{3,10,0},{10,10,0},{17,10,0}
    };
    if (capacity < sizeof days / sizeof *days) return 0;
    memcpy(out, days, sizeof days);
    return sizeof days / sizeof *days;
}

static size_t fiji_2023(unsigned year, SeasonLeagueDay *out, size_t capacity)
{
    (void)year;
    const SeasonLeagueDay days[] = {
        {25,1,0},{4,2,0},{11,2,0},{2,3,0},{15,3,0},{22,3,0},{29,3,0},{6,4,0},
        {14,4,0},{30,5,0},{9,6,0},{15,6,0},{22,6,0},{28,6,0},{6,7,0},{26,7,0},
        {9,8,0},{14,8,0}
    };
    if (capacity < sizeof days / sizeof *days) return 0;
    memcpy(out, days, sizeof days);
    return sizeof days / sizeof *days;
}

static size_t solomon_2023(unsigned year, SeasonLeagueDay *out, size_t capacity)
{
    (void)year;
    const SeasonLeagueDay days[] = {
        {29,3,0},{6,4,0},{13,4,0},{20,4,0},{27,4,0},{3,5,0},{10,5,0},{17,5,0},
        {24,5,0},{1,6,0},{8,6,0},{22,6,0},{5,7,0},{9,7,0},{19,7,0},{26,7,0},
        {2,8,0},{6,8,0},{9,8,0},{16,8,0},{23,8,0},{30,8,0}
    };
    if (capacity < sizeof days / sizeof *days) return 0;
    memcpy(out, days, sizeof days);
    return sizeof days / sizeof *days;
}

/* Generic divisions use a weekly round-robin before the January rollover. */
static size_t weekly_calendar(unsigned year, SeasonLeagueDay *out, size_t capacity, unsigned rounds)
{
    const unsigned months[] = {31, 28 + (year % 4 == 0 && (year % 100 || year % 400 == 0)),
                               31,30,31,30,31,31,30,31,30,31};
    if (capacity < rounds) return 0;
    unsigned day = 1, month = 2;
    for (unsigned i = 0; i < rounds; i++) {
        out[i] = (SeasonLeagueDay){(int)day, (int)month, 0};
        day += 7;
        if (day > months[month]) day -= months[month++];
    }
    return rounds;
}

#define WEEKLY(N) \
    static size_t weekly_##N(unsigned year, SeasonLeagueDay *out, size_t capacity) \
    { return weekly_calendar(year, out, capacity, N); }
WEEKLY(6)
WEEKLY(14)
WEEKLY(18)
WEEKLY(22)
WEEKLY(26)

static const SeasonOceaniaLeague leagues[] = {
    {"American Samoa", "ASM", "American Samoa National League", "FFAS National League", "american_samoa_national", 0, 2, weekly_22,
     {"Royal Puma", "Ilaoa & To'omata|Ilaoa & Toomata", "Pago Youth",
      "PanSa|Pansa", "Vaiala Tongan", "Utulei Youth",
      "Lion Heart", "Black Roses", "Green Bay",
      "Taputimu Youth", "Tafuna Jets"}},
    {"Cook Islands", "COK", "Cook Islands Round Cup", "Round Cup", "cook_round_cup", 0, 3, cook_2023,
     {"Avatiu FC|Avatiu|Avatiu Rarotonga", "Matavera-Ngatangiia FC|Matavera", "Nikao Sokattak FC|Nikao",
      "Puaikura FC|Arorangi", "Titikaveka FC|Titikaveka", "Tupapa Maraerenga FC|Tupapa FC|Tupapa Maraerenga"}},
    {"Fiji", "FIJ", "Fiji Premier League", "Premier League", "fiji_premier_league", 0, 2, fiji_2023,
     {"Ba", "Labasa|Labassa|Labasa FC", "Lautoka|Lautoka FC",
      "Nadi|Nadi FA", "Nadroga|Nadroga FC", "Navua|Navua FC",
      "Rewa|Rewa FA", "Suva|Suva FA", "Tailevu Naitasiri|Tailevu Naitasiri FC",
      "Tavua|Tavua FC"}},
    {"Kiribati", "KIR", "Kiribati Pro League", "KIFF Pro League", "kiribati_pro_league", 0, 2, weekly_26,
     {"Rainbow FC", "Tekinati FC", "Tentanini FC",
      "Goodlife FC", "Liema FC", "Eita FC",
      "Teaoraereke FC", "Waterfront FC", "Bairiki FC",
      "Dijoren FC", "Outbreak FC", "Profound FC",
      "Temwaiku FC", "Vodafone FC"}},
    {"New Caledonia", "NCD", "New Caledonia Super Ligue", "Super Ligue", "new_caledonia_super", 0, 2, weekly_22,
     {"AS Magenta|Magenta", "ASC Gaica|Gaica", "Hienghene Sport|Hienghene",
      "Tiga Sports|Tiga", "AS Lossi|Lossi", "SC Ne Drehu|Ne Drehu",
      "AS Mont-Dore|Mont-Dore", "AS Kunie|Kunie", "Horizon Patho",
      "AS Wetr|Wetr", "Dumbea FC|Dumbea", "AS Qanono|Qanono"}},
    {"New Zealand", "NZL", "New Zealand National League", "National League", "new_zealand_national", 0, 2, weekly_18,
     {"Wellington Olympic", "Auckland City", "Christchurch United|Christchurch United AFC",
      "Eastern Suburbs|Eastern Suburbs (NZL)", "Manurewa", "Cashmere Technical",
      "Auckland United", "Wellington Phoenix Reserves", "Napier City Rovers",
      "Petone"}},
    {"Papua New Guinea", "PNG", "PNG Premier Soccer League", "Premier Soccer League", "png_premier_soccer", 0, 2, weekly_14,
     {"Hekari United", "Port Moresby Strikers", "Lae City Dwellers",
      "Lae City", "Gulf Komara", "Morobe Wawens",
      "United Highlands", "Madang FC|Madang"}},
    {"Samoa", "WSM", "Samoa Upolu Premier League", "Upolu Premier League", "samoa_upolu_premier", 0, 2, weekly_22,
     {"Vaipuna SC|Vaipuna", "Lupe ole Soaga", "Vaivase-tai FC|Vaivase-tai",
      "Vaitele-uta SC|Vaitele-uta", "Lepea FC|Lepea", "Kiwi FC|Kiwi",
      "Lotopa", "Sogi SC|Sogi", "USP FC|USP",
      "Moaula", "Faatoia United|Fa'atoia United", "Alamagoto"}},
    {"Solomon Islands", "SOL", "Solomon Islands Telekom S-League", "Telekom S-League", "solomon_s_league", 0, 2, solomon_2023,
     {"Central Coast FC|Central Coast", "FC Juniper Tree|Juniper Tree", "Henderson Eels FC|Henderson Eels",
      "Honiara City FC|Honiara City", "KOSSA FC|Kossa|KOSSA|Kossa FC", "Laugu United FC|Laugu|Laugu United",
      "Marist FC|Marist|Marist Honiara", "Real Kakamora FC|Real Kakamora|Kakamora", "Solomon Warriors FC|Solomon Warriors|Solomon Warriors F.C.|Uncles",
      "SOSA FC|SOSA|Sosa FC", "Southern United|Southern United FC", "Waneagu United"}},
    {"Tahiti", "TAH", "Tahiti Ligue 1", "Ligue 1", "tahiti_ligue_1", 0, 2, weekly_22,
     {"AS Tefana|Tefana", "AS Pirae|Pirae", "AS Venus|Venus",
      "AS Central Sport|Central Sport", "AS Dragon|Dragon", "AS Tamarii Punaruu|Punaruu",
      "AS Pueu|Pueu", "AS Taiarapu|Taiarapu", "AS Tamarii Temanava|Temanava",
      "AS Tiare Tahiti|Tiare Tahiti", "AS Excelsior|Excelsior", "AS Jeunes Tahitiens|Jeunes Tahitiens"}},
    {"Tonga", "TON", "Tonga Major League", "Major League", "tonga_major", 0, 2, weekly_14,
     {"Navutoka", "Veitongo", "Nukuhetulu",
      "Folaha", "Lavengatonga", "Lotoha'apai|Lotohaapai",
      "Marist"}},
    {"Tuvalu", "TUV", "Tuvalu A-Division", "A-Division", "tuvalu_a_division", 2021, 1, tuvalu_2021,
     {"Ha'apai", "Lakena United", "Manu Laeva",
      "Nauti", "Niutao", "Tamanuku",
      "Tofaga", "Vaoloa"}},
    {"Tuvalu", "TUV", "Tuvalu A-Division", "A-Division", "tuvalu_a_division", 0, 1, tuvalu_2023,
     {"Ha'apai", "Manu Laeva", "Nauti",
      "Tamanuku", "Tofaga", "Vaoloa"}},
    {"Vanuatu", "VAN", "Vanuatu Port Vila Premier League", "Port Vila Premier", "vanuatu_port_vila", 0, 2, weekly_22,
     {"Ifira Black Bird|Ifira Black Bird FC", "Galaxy FC", "Yatel FC|Yatel",
      "North Efate United", "Tupuji Imere|Tupuji Imere FC", "Tafea FC|Tafea",
      "Erakor Golden Star", "Mauriki FC|Mauriki", "Penama FC|Penama",
      "Seveners United", "Shepherds United", "Mauwia FC|Mauwia"}},
    {"Micronesia", "FSM", "Micronesia National League", "National League", "micronesia_national", 0, 2, weekly_6,
     {"Island Pit-Bulls", "SDA United", "International FC",
      "College of Micronesia"}},
    {"Marshall Islands", "MHL", "Marshall Islands National League", "National League", "marshall_national", 0, 2, weekly_6,
     {"Majuro FC", "Ebeye FC", "Jaluit FC",
      "Wotje FC"}},
    {"Nauru", "NRU", "Nauru National League", "National League", "nauru_national", 0, 2, weekly_6,
     {"Yaren FC", "Aiwo FC", "Anabar FC",
      "Denigomodu FC"}},
    {"Palau", "PLW", "Palau National League", "National League", "palau_national", 0, 2, weekly_6,
     {"Kramers FC", "Team Bangladesh", "Melekeok FC",
      "Daewoo Ngatpang"}},
    {"Niue", "NIU", "Niue National League", "National League", "niue_national", 0, 2, weekly_6,
     {"Alofi FC", "Avatele FC", "Hakupu FC",
      "Mutalau FC"}},
};

const SeasonOceaniaLeague *season_oceania_leagues(size_t *count)
{
    *count = sizeof leagues / sizeof *leagues;
    return leagues;
}

int season_oceania_uses_edition(const SeasonOceaniaLeague *league, unsigned year)
{
    if (league->edition) return league->edition == year;
    return year != 2021 || strcmp(league->code, "TUV") != 0;
}

const char *season_oceania_file(const char *name)
{
    for (size_t i = 0; name && i < sizeof leagues / sizeof *leagues; i++)
        if (!strcmp(name, leagues[i].name)) return leagues[i].key;
    return NULL;
}

const char *season_oceania_alternate_code(const char *code)
{
    if (!strcmp(code, "ASM")) return "ASA";
    if (!strcmp(code, "NCD")) return "NCL";
    if (!strcmp(code, "WSM")) return "SAM";
    if (!strcmp(code, "TON")) return "TGA";
    return code;
}

void rt_register_oceania_leagues(void)
{
    unsigned updates = season_installed_updates();
    unsigned start = (unsigned)season_start_year();
    size_t oceania_count = updates & SEASON_UPDATE_OCEANIA ? sizeof leagues / sizeof *leagues : 0;
    for (size_t i = 0; i < oceania_count; i++) {
        const SeasonOceaniaLeague *league = &leagues[i];
        if (!season_oceania_uses_edition(league, start)) continue;
        uint32_t record = season_comps_regional_record(league->name, league->nation, league->code,
                                                      season_oceania_alternate_code(league->code));
        if (!record) continue;
        uint32_t nation = rd32(g_mem, record + COMP_NATION);
        if (!nation) continue;

        SeasonLeagueDay days[SEASON_DOMESTIC_MAX_DAYS];
        size_t count = league->calendar(start, days, SEASON_DOMESTIC_MAX_DAYS);
        if (!count) continue;
        SeasonDomesticEntry entry = {
            .nation = nation, .record = record, .year = start,
            .region = SEASON_UPDATE_OCEANIA, .meetings = league->meetings, .weekday = -1, .start = days[0],
            .end = days[count - 1], .update_day = 13, .calendar = league->calendar
        };
        season_domestic_register(&entry);
    }
    for (unsigned i = 0; i < SEASON_DOMESTIC_CATALOG_COUNT; i++) {
        SeasonDomesticCatalog catalog = season_domestic_catalog(i);
        if (updates & catalog.update)
            season_register_domestic_leagues(&catalog);
    }
}
