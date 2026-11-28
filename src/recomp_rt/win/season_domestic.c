#include "season_domestic.h"
#include "win.h"
#include "season_league_entries.h"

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

enum {
    F_NEW = 0x944cf1u,
    F_KOR_LEAGUE = 0x66ae70u,
    F_KOR_LEAGUE_DELETE = 0x66b080u,
    LEAGUE_SIZE = 0xeeu,
    LEAGUE_CLUBS = 0x3eu,
    LEAGUE_YEAR = 0x40u,
    LEAGUE_TABLE = 0xb1u
};

typedef struct {
    uint32_t object;
    unsigned clubs;
    unsigned meetings;
    int weekday;
    SeasonDomesticDates calendar;
} DomesticLeague;

static DomesticLeague domestic[SEASON_LEAGUE_ACTIVE_CAPACITY];

static const DomesticLeague *domain(uint32_t object)
{
    if (object)
        for (size_t i = 0; i < sizeof domestic / sizeof *domestic; i++)
            if (domestic[i].object == object) return &domestic[i];
    return NULL;
}

void season_domestic_reset(void)
{
    memset(domestic, 0, sizeof domestic);
}

unsigned rt_domestic_club_count(uint32_t league, unsigned original)
{
    const DomesticLeague *rules = domain(league);
    return rules ? rules->clubs : original;
}

unsigned rt_domestic_meetings(uint32_t league)
{
    const DomesticLeague *rules = domain(league);
    return rules ? rules->meetings : 3;
}

uint32_t season_domestic_make(uint32_t record, uint32_t nation, unsigned year,
                              unsigned meetings, int weekday, SeasonDomesticDates calendar)
{
    if (!calendar || year < 1800 || year >= 3000 || meetings < 1 ||
        meetings > 2 || weekday < -1 || weekday > 6)
        return 0;

    uint32_t clubs[SEASON_DOMESTIC_MAX_CLUBS];
    unsigned count = (unsigned)season_domestic_clubs(record, nation, clubs);
    if (!count) return 0;

    DomesticLeague *entry = NULL;
    for (size_t i = 0; i < sizeof domestic / sizeof *domestic; i++)
        if (!domestic[i].object) {
            entry = &domestic[i];
            break;
        }
    if (!entry) return 0;

    Cpu caller = cpu;
    const uint32_t size[] = {LEAGUE_SIZE};
    uint32_t object = rt_callback(F_NEW, 1, size);
    if (!object || rt_unwinding) return 0;

    *entry = (DomesticLeague){object, count, meetings, weekday, calendar};
    const uint32_t args[] = {year, record};
    cpu.ecx = object;
    rt_callback(F_KOR_LEAGUE, 2, args);
    if (rt_unwinding) {
        memset(entry, 0, sizeof *entry);
        return 0;
    }
    if (!rd32(g_mem, object + LEAGUE_TABLE) || rd16(g_mem, object + LEAGUE_CLUBS) != count) {
        memset(entry, 0, sizeof *entry);
        const uint32_t delete_args[] = {1};
        cpu.ecx = object;
        rt_callback(F_KOR_LEAGUE_DELETE, 1, delete_args);
        if (!rt_unwinding) cpu = caller;
        return 0;
    }
    cpu = caller;
    return object;
}

void o_0066b130(void);
RT_WRAP(0066b130, domestic_round_table)
{
    const DomesticLeague *rules = domain(cpu.ecx);
    if (!rules || (uint8_t)rt_arg(0) != 0xffu) {
        o_0066b130();
        return;
    }

    uint32_t count = rt_arg(1), stage = rt_arg(2), league = rt_arg(3);
    unsigned year = rd16(g_mem, cpu.ecx + LEAGUE_YEAR);
    SeasonLeagueDay dates[SEASON_DOMESTIC_MAX_DAYS];
    size_t days = rules->calendar(year, dates, SEASON_DOMESTIC_MAX_DAYS);
    uint32_t table = season_domestic_schedule(year, rules->clubs, rules->meetings,
                                             dates, days, rules->weekday);
    if (rt_unwinding) return;
    wr16(g_mem, count, table ? (uint16_t)days : 0);
    wr16(g_mem, stage, 0);
    if (league) wr32(g_mem, league, 1);
    rt_ret_stdcall(table, 16);
}
