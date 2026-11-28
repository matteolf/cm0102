#include "win.h"
#include "season.h"
#include "season_comps.h"
#include "season_domestic.h"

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

static size_t samoa_2023(unsigned year, SeasonLeagueDay *out, size_t capacity)
{
    (void)year;
    const SeasonLeagueDay days[] = {
        {25,3,0},{2,4,0},{10,4,0},{16,4,0},{30,4,0},{6,5,0},{20,5,0},{27,5,0},
        {4,6,0},{18,6,0},{25,6,0},{22,7,0},{29,7,0},{5,8,0},{12,8,0},{10,9,0},
        {16,9,0},{21,9,0},{23,9,0},{28,9,0},{30,9,0},{4,10,0}
    };
    if (capacity < sizeof days / sizeof *days) return 0;
    memcpy(out, days, sizeof days);
    return sizeof days / sizeof *days;
}

static size_t papua_new_guinea_2023(unsigned year, SeasonLeagueDay *out, size_t capacity)
{
    (void)year;
    const SeasonLeagueDay days[] = {
        {1,6,0},{8,6,0},{15,6,0},{22,6,0},{29,6,0},{5,7,0},{12,7,0},{2,8,0},
        {9,8,0},{16,8,0},{23,8,0},{30,8,0},{21,9,0},{28,9,0}
    };
    if (capacity < sizeof days / sizeof *days) return 0;
    memcpy(out, days, sizeof days);
    return sizeof days / sizeof *days;
}

static size_t american_samoa_2023(unsigned year, SeasonLeagueDay *out, size_t capacity)
{
    (void)year;
    const SeasonLeagueDay days[] = {
        {5,7,0},{12,7,0},{26,7,0},{2,8,0},{4,8,0},{9,8,0},{16,8,0},{23,8,0},
        {30,8,0},{7,9,0},{9,9,0}
    };
    if (capacity < sizeof days / sizeof *days) return 0;
    memcpy(out, days, sizeof days);
    return sizeof days / sizeof *days;
}

static void register_division(unsigned start, const char *name, const char *country,
                              unsigned expected, unsigned meetings, SeasonDomesticDates calendar)
{
    uint32_t record = season_comps_record(name);
    if (!record) return;
    uint32_t nation = rd32(g_mem, record + COMP_NATION);
    if (!nation || strcmp(win_str(nation + 4), country)) return;
    uint32_t clubs[SEASON_DOMESTIC_MAX_CLUBS];
    if (season_domestic_clubs(record, nation, clubs) != expected) return;

    SeasonLeagueDay days[SEASON_DOMESTIC_MAX_DAYS];
    size_t count = calendar(start, days, SEASON_DOMESTIC_MAX_DAYS);
    if (!count) return;
    SeasonDomesticEntry entry = {
        .nation = nation, .record = record, .year = start,
        .meetings = meetings, .weekday = -1, .start = days[0], .end = days[count - 1],
        .update_day = 13, .calendar = calendar
    };
    season_domestic_register(&entry);
}

/* Runs after the original league table has been initialized. */
void rt_register_oceania_leagues(void)
{
    int start = season_start_year();
    if (start == 2021)
        register_division(2021, "Tuvalu A-Division", "Tuvalu", 8, 1, tuvalu_2021);
    if (start == 2023) {
        register_division(2023, "Cook Islands Round Cup", "Cook Islands", 6, 3, cook_2023);
        register_division(2023, "Fiji Premier League", "Fiji", 10, 2, fiji_2023);
        register_division(2023, "Telekom S-League", "Solomon Islands", 12, 2, solomon_2023);
        register_division(2023, "Upolu Premier League", "Samoa", 12, 2, samoa_2023);
        register_division(2023, "Papua New Guinea Premier Soccer League", "Papua New Guinea", 8, 2, papua_new_guinea_2023);
        register_division(2023, "FFAS National League", "American Samoa", 11, 1, american_samoa_2023);
        register_division(2023, "Tuvalu A-Division", "Tuvalu", 6, 1, tuvalu_2023);
    }
}
