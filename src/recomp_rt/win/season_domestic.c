#include "season_domestic.h"
#include "win.h"
#include "season_league_entries.h"
#include "season_change.h"
#include "start_date.h"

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

static unsigned days_before_year(unsigned year)
{
    unsigned prior = year - 1;
    return 365 * prior + prior / 4 - prior / 100 + prior / 400;
}

size_t season_domestic_italian_calendar(unsigned year, unsigned clubs, SeasonLeagueDay *days, size_t room)
{
    if (year < 1800 || year >= 3000 || clubs < 2 || clubs > SEASON_DOMESTIC_MAX_CLUBS) return 0;
    unsigned rounds = 2 * (clubs + (clubs & 1u) - 1);
    if (!days || room < rounds) return 0;

    unsigned august = days_before_year(year);
    for (int month = 1; month < 8; month++) august += start_date_days(year, month);
    unsigned opening = august + 14;
    opening += (13 - opening % 7) % 7;     /* Sunday on or after 15 August. */
    unsigned closing = days_before_year(year + 1);
    for (int month = 1; month <= 5; month++) closing += start_date_days(year + 1, month);
    closing--;
    closing -= (closing % 7 + 1) % 7;      /* Last Sunday in May. */

    unsigned weeks = (closing - opening) / 7;
    unsigned per_week = rounds <= weeks + 1 ? 1 : 2;
    int month = 8, calendar_year = (int)year;
    unsigned month_start = august, length = (unsigned)start_date_days(calendar_year, month);
    for (unsigned i = 0; i < rounds; i++) {
        unsigned slot = i * weeks * per_week / (rounds - 1);
        unsigned date = opening + 7 * (slot / per_week) + 3 * (slot % per_week);
        while (date >= month_start + length) {
            month_start += length;
            if (++month == 13) {
                month = 1;
                calendar_year++;
            }
            length = (unsigned)start_date_days(calendar_year, month);
        }
        days[i] = (SeasonLeagueDay){(int)(date - month_start + 1), month - 1, calendar_year - (int)year};
    }
    return rounds;
}

uint32_t season_domestic_schedule(unsigned year, unsigned clubs, unsigned meetings,
                                  const SeasonLeagueDay *dates, size_t date_count, int weekday)
{
    if (!dates || year < 1800 || year >= 3000 || clubs < 2 ||
        clubs > SEASON_DOMESTIC_MAX_CLUBS || meetings < 1 || meetings > 3 ||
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

static DomesticLeague domestic[SEASON_COMP_LIMIT];
static size_t domestic_used;

static const DomesticLeague *domain(uint32_t object)
{
    if (object)
        for (size_t i = 0; i < domestic_used; i++)
            if (domestic[i].object == object) return &domestic[i];
    return NULL;
}

void season_domestic_reset(void)
{
    memset(domestic, 0, domestic_used * sizeof *domestic);
    domestic_used = 0;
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
    if ((!calendar && meetings != 2) || year < 1800 || year >= 3000 || meetings < 1 ||
        meetings > 3 || weekday < -1 || weekday > 6)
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
    if (entry == domestic + domestic_used) domestic_used++;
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
    size_t days = rules->calendar ? rules->calendar(year, dates, SEASON_DOMESTIC_MAX_DAYS) :
                                  season_domestic_italian_calendar(year, rules->clubs, dates, SEASON_DOMESTIC_MAX_DAYS);
    uint32_t table = season_domestic_schedule(year, rules->clubs, rules->meetings,
                                             dates, days, rules->weekday);
    if (rt_unwinding) return;
    wr16(g_mem, count, table ? (uint16_t)days : 0);
    wr16(g_mem, stage, 0);
    if (league) wr32(g_mem, league, 1);
    rt_ret_stdcall(table, 4);
}

enum {
    ENTRY_NATION = 0,
    ENTRY_CREATOR = 8,
    ENTRY_UPDATE_DAY = 0x15u,
    ENTRY_TWO_YEARS = 0x17u,
    ENTRY_YEAR_STEP = 0x1du,
    ENTRY_START = 0x2au,
    ENTRY_END = 0x39u,
    F_DATE_CTOR = 0x549f70u
};

static SeasonDomesticEntry definitions[SEASON_LEAGUE_ACTIVE_CAPACITY - SEASON_LEAGUE_ENTRY_COUNT];

static void domestic_create_entry(void)
{
    uint32_t entry = rt_arg(0);
    uint32_t first = season_league_entry_address(SEASON_LEAGUE_ENTRY_COUNT);
    uint32_t end = season_league_entry_address(rt_league_entry_count());
    if (entry < first || entry >= end || (entry - first) % SEASON_LEAGUE_ENTRY_SIZE) {
        rt_ret_cdecl(0);
        return;
    }
    unsigned slot = (entry - first) / SEASON_LEAGUE_ENTRY_SIZE;
    const SeasonDomesticEntry *d = &definitions[slot];
    uint32_t year = rd16(g_mem, entry + ENTRY_START + 11);
    uint32_t object = season_domestic_make(d->record, d->nation, year,
                                          d->meetings, d->weekday, d->calendar);
    if (rt_unwinding) return;
    int added = object && season_change_add_comp(SEASON_LEAGUE_ENTRY_COUNT + (int)slot, object);
    if (!rt_unwinding) rt_ret_cdecl(added);
}

static int entry_date(uint32_t field, unsigned year, const SeasonLeagueDay *date)
{
    unsigned calendar_year = year + (unsigned)date->year_off;
    const uint32_t args[] = {(uint32_t)date->day, (uint32_t)date->month, calendar_year, UINT32_MAX};
    Cpu saved = cpu;
    cpu.ecx = field;
    rt_callback(F_DATE_CTOR, 4, args);
    if (rt_unwinding) return 0;
    cpu = saved;
    wr16(g_mem, field + 8, (uint16_t)date->day);
    g_mem[field + 10] = (uint8_t)date->month;
    wr16(g_mem, field + 11, (uint16_t)calendar_year);
    wr16(g_mem, field + 13, UINT16_MAX);
    return 1;
}

int season_domestic_register(const SeasonDomesticEntry *d)
{
    if (!d || !d->nation || !d->record || (!d->calendar && d->meetings != 2) || d->year < 1800 ||
        d->year >= 2999 || d->meetings < 1 || d->meetings > 3 ||
        d->weekday < -1 || d->weekday > 6 || d->update_day > 365 || d->start.year_off)
        return 0;
    int start = date_key(&d->start, d->year), end = date_key(&d->end, d->year);
    if (!start || end <= start) return 0;

    unsigned index = rt_league_entry_count();
    if (index >= SEASON_LEAGUE_ACTIVE_CAPACITY) return 0;
    for (unsigned i = 0; i < index; i++)
        if (rd32(g_mem, season_league_entry_address(i) + ENTRY_NATION) == d->nation)
            return 0;
    uint32_t clubs[SEASON_DOMESTIC_MAX_CLUBS];
    if (!season_domestic_clubs(d->record, d->nation, clubs)) return 0;

    uint32_t creator = rt_host_fn("domestic_create_entry", domestic_create_entry);
    if (!creator) return 0;
    uint32_t entry = season_league_entry_address(index);
    memset(g_mem + entry, 0, SEASON_LEAGUE_ENTRY_SIZE);
    if (!entry_date(entry + ENTRY_START, d->year, &d->start) ||
        !entry_date(entry + ENTRY_END, d->year, &d->end))
        return 0;

    definitions[index - SEASON_LEAGUE_ENTRY_COUNT] = *d;
    wr16(g_mem, entry + ENTRY_UPDATE_DAY, (uint16_t)d->update_day);
    wr32(g_mem, entry + ENTRY_TWO_YEARS, (uint32_t)!!d->end.year_off);
    wr16(g_mem, entry + ENTRY_YEAR_STEP, 1);
    wr32(g_mem, entry + ENTRY_CREATOR, creator);
    wr32(g_mem, entry + ENTRY_NATION, d->nation);
    return 1;
}

void season_domestic_clear_entries(void)
{
    memset(definitions, 0, sizeof definitions);
}

/* The selector groups regional leagues by catalog, independently of the
 * continent field in the chosen database. */
unsigned season_domestic_setup_region(unsigned index)
{
    if (index < SEASON_LEAGUE_ENTRY_COUNT || index >= SEASON_LEAGUE_ACTIVE_CAPACITY) return 0;
    return definitions[index - SEASON_LEAGUE_ENTRY_COUNT].region;
}
