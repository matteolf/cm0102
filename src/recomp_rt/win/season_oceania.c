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

/* Runs after the original has built its league table on the selector and
 * load paths. A normal Gold database has no Tuvalu division, so no row is added. */
void rt_register_oceania_leagues(void)
{
    int start = season_start_year();
    unsigned expected;
    SeasonDomesticDates calendar;
    switch (start) {
    case 2021: expected = 8; calendar = tuvalu_2021; break;
    case 2023: expected = 6; calendar = tuvalu_2023; break;
    default: return;
    }

    uint32_t record = season_comps_record("Tuvalu A-Division");
    if (!record) return;
    uint32_t nation = rd32(g_mem, record + COMP_NATION);
    if (!nation || strcmp(win_str(nation + 4), "Tuvalu")) return;
    uint32_t clubs[SEASON_DOMESTIC_MAX_CLUBS];
    if (season_domestic_clubs(record, nation, clubs) != expected) return;

    SeasonLeagueDay days[SEASON_DOMESTIC_MAX_DAYS];
    size_t count = calendar((unsigned)start, days, SEASON_DOMESTIC_MAX_DAYS);
    if (!count) return;
    SeasonDomesticEntry entry = {
        .nation = nation, .record = record, .year = (unsigned)start,
        .meetings = 1, .weekday = -1, .start = days[0], .end = days[count - 1],
        .update_day = 13, .calendar = calendar
    };
    season_domestic_register(&entry);
}
