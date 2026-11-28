#include "season_domestic.h"
#include "win.h"

enum {
    CLUB_TABLE = 0xae23b4u,
    CLUB_COUNT = 0xae235cu,
    NATION_COUNT = 0xae2350u,
    CLUB_SIZE = 0x245u,
    CLUB_NATION = 0x53u,
    CLUB_DIVISION = 0x57u
};

size_t season_domestic_clubs(uint32_t competition, uint32_t nation,
                            uint32_t clubs[SEASON_DOMESTIC_MAX_CLUBS])
{
    uint32_t table = rd32(g_mem, CLUB_TABLE);
    uint32_t rows = rd32(g_mem, CLUB_COUNT);
    uint32_t nations = rd32(g_mem, NATION_COUNT);
    if (!competition || !nation || !table || !nations || nations > rows / 2 ||
        rows > (UINT32_MAX - table) / CLUB_SIZE)
        return 0;

    size_t result = 0;
    uint32_t club_end = table + (rows - 2 * nations) * CLUB_SIZE;
    for (uint32_t club = table; club < club_end; club += CLUB_SIZE) {
        if (rd32(g_mem, club + CLUB_NATION) != nation ||
            rd32(g_mem, club + CLUB_DIVISION) != competition)
            continue;
        if (result == SEASON_DOMESTIC_MAX_CLUBS) return 0;
        clubs[result++] = club;
    }
    return result >= 2 ? result : 0;
}

static int date_key(const SeasonLeagueDay *date, unsigned year)
{
    static const int month_days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (date->year_off < 0 || date->year_off > 1 ||
        date->month < 0 || date->month >= 12 || date->day < 1)
        return 0;
    unsigned calendar_year = year + (unsigned)date->year_off;
    int leap = calendar_year % 4 == 0 && (calendar_year % 100 != 0 || calendar_year % 400 == 0);
    if (date->day > month_days[date->month] + (date->month == 1 && leap))
        return 0;
    return (date->year_off * 12 + date->month) * 32 + date->day;
}

uint32_t season_domestic_schedule(unsigned year, unsigned clubs, unsigned meetings,
                                  const SeasonLeagueDay *dates, size_t date_count, int weekday)
{
    if (!dates || year < 1800 || year >= 3000 || clubs < 2 ||
        clubs > SEASON_DOMESTIC_MAX_CLUBS || meetings < 1 || meetings > 2 ||
        weekday < -1 || weekday > 6)
        return 0;
    unsigned rounds = (clubs + (clubs & 1u) - 1u) * meetings;
    if (rounds > SEASON_DOMESTIC_MAX_DAYS || date_count != rounds)
        return 0;
    int previous = 0;
    for (unsigned i = 0; i < rounds; i++) {
        int current = date_key(&dates[i], year);
        if (current <= previous) return 0;
        previous = current;
    }
    return season_uefa_league_table(year, (int)rounds, dates, weekday);
}
