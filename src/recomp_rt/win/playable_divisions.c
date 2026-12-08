#include "win.h"
#include "playable_divisions.h"
#include "season_change.h"
#include "season_league_entries.h"
#include "season_divisions.h"

#include <strings.h>

#include <string.h>

enum {
    CLUB_TABLE = 0xae23b4u, CLUB_COUNT = 0xae235cu, CLUB_SIZE = 0x245u,
    NATION_COUNT = 0xae2350u, NATION_TABLE = 0xae23a8u, NATION_SIZE = 0x122u,
    NATION_LIMIT = 1024, CLUB_NATION = 0x53u, CLUB_DIVISION = 0x57u,
    COMP_TABLE = 0xae23d0u, COMP_COUNT = 0xae2378u, COMP_SIZE = 0x6bu, COMP_NATION = 0x5du
};

static uint8_t restricted[NATION_LIMIT / 8];
static uint8_t enabled[SEASON_COMP_LIMIT / 8];
enum { HAS_CLUBS = 2, LEAGUE = 4, EXTRA = 8 };
static uint8_t catalog[SEASON_COMP_LIMIT];
static unsigned catalog_year;
static unsigned restriction_count;

_Static_assert(SEASON_COMP_LIMIT == 0x1000, "selection widget IDs reserve 4096 records");

/* Competition keys used by the native domestic creators. For a league with
 * several groups, list the records held by its clubs as well as the parent. */
static const uint32_t league_keys[] = {
    0x9cf654, 0x9cf658,                                        /* Argentina */
    0x9cf89c,                                                  /* Australia */
    0x9cf59c, 0x9cf5a0, 0x9cf5a4, 0x9cf5a8, 0x9cf7c4,        /* Belgium */
    0x9cf9ec, 0x9cf9e0, 0x9cf9ac,                             /* Brazil */
    0x9cf8a4, 0x9cf8a8, 0x9cf8ac,                             /* Croatia */
    0x9cf5ac, 0x9cf5b0, 0x9cf5b4,                             /* Denmark */
    0x9cf5bc, 0x9cf5c0, 0x9cf5c4, 0x9cf5c8,                  /* England */
    0x9cf7e8, 0x9cf7ec, 0x9cf7f0, 0x9cf7f8,                  /* Finland */
    0x9cf5cc, 0x9cf5d0, 0x9cf5d4,                             /* France */
    0x9cf54c, 0x9cf550,                                        /* Germany */
    0x9cf86c, 0x9cf870,                                        /* Greece */
    0x9cf568, 0x9cf56c,                                        /* Holland */
    0x9cf80c, 0x9cf810,                                        /* Ireland */
    0x9cf570, 0x9cf574, 0x9cf578, 0x9cf57c,                  /* Italy */
    0x9cf65c, 0x9cf768,                                        /* Japan */
    0x9cf8b0, 0x9cf8b4,                                        /* Northern Ireland */
    0x9cf6bc, 0x9cf6c0,                                        /* Norway */
    0x9cf858, 0x9cf85c,                                        /* Poland */
    0x9cf60c, 0x9cf610,                                        /* Portugal */
    0x9cf930, 0x9cf92c,                                        /* Russia */
    0x9cf5dc, 0x9cf5e0, 0x9cf5e4, 0x9cf5e8,                  /* Scotland */
    0x9cfa00,                                                  /* South Korea */
    0x9cf624, 0x9cf628,                                        /* Spain */
    0x9cf5ec, 0x9cf5f0,                                        /* Sweden */
    0x9cf8d8, 0x9cf8dc, 0x9cf8e0, 0x9cf8e4, 0x9cf8e8,
    0x9cf8ec, 0x9cf8f0, 0x9cf8f4,                             /* Turkey */
    0x9cf590,                                                  /* United States */
    0x9cf94c                                                   /* Wales */
};

static const uint32_t extra_keys[] = {
    0x9cf69c,                                                  /* England Conference */
    0x9cf554, 0x9cf558, 0x9cf55c, 0x9cf560, 0x9cf564,        /* German regional */
    0x9cf580, 0x9cf584, 0x9cf588,                             /* Italian C2 */
    0x9cf614, 0x9cf618, 0x9cf61c, 0x9cf7c0,                  /* Portuguese B */
    0x9cf62c, 0x9cf630, 0x9cf634, 0x9cf638, 0x9cf7b8,        /* Spanish B */
    0x9cf5f4, 0x9cf5f8, 0x9cf5fc, 0x9cf600, 0x9cf604,
    0x9cf608, 0x9cf7c8                                         /* Swedish second */
};

static const char *const additional_leagues[] = {
    SEASON_DIV_GRE_RECORD,
#define PYRAMID_GROUP(entry, key, title, name) name,
#define PYRAMID_LINK(entry, lower, upper, slot)
#define PYRAMID_RESERVE(entry, name)
#include "season_pyramid_profiles.inc"
#undef PYRAMID_GROUP
#undef PYRAMID_LINK
#undef PYRAMID_RESERVE
};
static uint32_t catalog_clubs, catalog_comps;

static int marked(const uint8_t *set, unsigned id)
{
    return (set[id / 8] >> (id % 8)) & 1;
}

static void mark(uint8_t *set, unsigned id, int value)
{
    uint8_t mask = (uint8_t)(1u << (id % 8));
    if (value) set[id / 8] |= mask;
    else set[id / 8] &= (uint8_t)~mask;
}

static unsigned row_id(uint32_t row, uint32_t table, uint32_t size, uint32_t count, unsigned limit)
{
    if (!table || row < table || (row - table) % size) return limit;
    unsigned id = (row - table) / size;
    return id < count && id < limit ? id : limit;
}

static unsigned division_id(uint32_t record)
{
    return row_id(record, rd32(g_mem, COMP_TABLE), COMP_SIZE, rd32(g_mem, COMP_COUNT), SEASON_COMP_LIMIT);
}

static unsigned nation_id(uint32_t nation)
{
    return row_id(nation, rd32(g_mem, NATION_TABLE), NATION_SIZE, rd32(g_mem, NATION_COUNT), NATION_LIMIT);
}

void playable_divisions_reset(void)
{
    memset(restricted, 0, sizeof restricted);
    memset(enabled, 0, sizeof enabled);
    catalog_clubs = catalog_comps = 0;
    restriction_count = 0;
}

void playable_divisions_scan(unsigned year)
{
    uint32_t clubs = rd32(g_mem, CLUB_TABLE), comps = rd32(g_mem, COMP_TABLE);
    if (clubs == catalog_clubs && comps == catalog_comps && year == catalog_year) return;
    catalog_year = year;
    catalog_clubs = clubs;
    catalog_comps = comps;
    memset(catalog, 0, sizeof catalog);
    uint32_t count = rd32(g_mem, CLUB_COUNT), nations = rd32(g_mem, NATION_COUNT);
    if (!clubs || nations > count / 2 || count > (UINT32_MAX - clubs) / CLUB_SIZE) return;
    uint32_t national = 2 * nations;
    for (unsigned i = 0; i < sizeof league_keys / sizeof *league_keys; i++) {
        unsigned id = rd32(g_mem, league_keys[i]);
        if (id < SEASON_COMP_LIMIT) catalog[id] |= LEAGUE;
    }
    for (unsigned i = 0; i < sizeof extra_keys / sizeof *extra_keys; i++) {
        unsigned id = rd32(g_mem, extra_keys[i]);
        if (id < SEASON_COMP_LIMIT) catalog[id] |= LEAGUE | EXTRA;
    }
    /* The former C2/A record represents Serie C group C in this era. */
    unsigned serie_c = rd32(g_mem, 0x9cf580u);
    if (year >= 2014 && serie_c < SEASON_COMP_LIMIT) catalog[serie_c] &= (uint8_t)~EXTRA;
    for (uint32_t i = 0; i < count - national; i++) {
        uint32_t record = rd32(g_mem, clubs + i * CLUB_SIZE + CLUB_DIVISION);
        unsigned id = division_id(record);
        if (id < SEASON_COMP_LIMIT && (catalog[id] & 3) < HAS_CLUBS) catalog[id]++;
    }
    uint32_t records = rd32(g_mem, COMP_COUNT);
    for (unsigned id = 0; comps && id < records && id < SEASON_COMP_LIMIT; id++) {
        if (!(catalog[id] & HAS_CLUBS) || (catalog[id] & LEAGUE)) continue;
        const char *name = win_str(comps + id * COMP_SIZE + 4);
        for (unsigned i = 0; i < sizeof additional_leagues / sizeof *additional_leagues; i++)
            if (!strcasecmp(name, additional_leagues[i])) catalog[id] |= LEAGUE;
    }
}

static int selectable(uint32_t record, uint32_t nation, unsigned id)
{
    return (catalog[id] & (HAS_CLUBS | LEAGUE)) == (HAS_CLUBS | LEAGUE) &&
        rd32(g_mem, record + COMP_NATION) == nation &&
        (!(catalog[id] & EXTRA) || (g_mem[nation + 0x11cu] & 4));
}

uint32_t playable_division_next(uint32_t nation, uint32_t first)
{
    uint32_t comps = rd32(g_mem, COMP_TABLE), count = rd32(g_mem, COMP_COUNT);
    unsigned id = first ? division_id(first) + 1 : 0;
    for (; comps && id < count && id < SEASON_COMP_LIMIT; id++) {
        uint32_t record = comps + id * COMP_SIZE;
        if (selectable(record, nation, id)) return record;
    }
    return 0;
}

unsigned playable_divisions_count(uint32_t nation)
{
    unsigned count = 0;
    for (uint32_t record = 0; (record = playable_division_next(nation, record));) count++;
    return count;
}

int playable_division_allowed(uint32_t nation, uint32_t record)
{
    if (!restriction_count) return 1;
    unsigned n = nation_id(nation);
    if (n >= NATION_LIMIT || !marked(restricted, n)) return 1;
    unsigned d = division_id(record);
    return d < SEASON_COMP_LIMIT && marked(enabled, d);
}

int playable_club_allowed(uint32_t club)
{
    if (!club || !restriction_count) return 1;
    uint32_t base = rd32(g_mem, CLUB_TABLE), count = rd32(g_mem, CLUB_COUNT);
    uint32_t nations = rd32(g_mem, NATION_COUNT);
    unsigned id_in_table = row_id(club, base, CLUB_SIZE, count, count);
    if (nations <= count / 2 && id_in_table >= count - 2 * nations && id_in_table < count)
        return 1; /* national teams occupy the last rows */
    uint32_t record = rd32(g_mem, club + CLUB_DIVISION);
    unsigned id = division_id(record);
    uint32_t nation = id < SEASON_COMP_LIMIT ? rd32(g_mem, record + COMP_NATION) : 0;
    if (!nation) nation = rd32(g_mem, club + CLUB_NATION);
    return playable_division_allowed(nation, record);
}

int playable_division_toggle(uint32_t nation, uint32_t record, int only)
{
    unsigned n = nation_id(nation), id = division_id(record);
    if (n >= NATION_LIMIT || id >= SEASON_COMP_LIMIT || !selectable(record, nation, id)) return 0;
    unsigned total = 0, selected = 0;
    for (uint32_t comp = 0; (comp = playable_division_next(nation, comp));) {
        total++;
        selected += (only ? comp == record :
                     playable_division_allowed(nation, comp) ^ (comp == record));
    }
    if (!selected || total < 2) return 0;
    for (uint32_t comp = 0; (comp = playable_division_next(nation, comp));) {
        int include = only ? comp == record :
            playable_division_allowed(nation, comp) ^ (comp == record);
        mark(enabled, division_id(comp), include);
    }
    restriction_count -= marked(restricted, n);
    mark(restricted, n, selected < total);
    restriction_count += marked(restricted, n);
    return 1;
}

void playable_division_validate(uint32_t nation)
{
    if (!restriction_count) return;
    unsigned n = nation_id(nation);
    if (n >= NATION_LIMIT || !marked(restricted, n)) return;
    for (uint32_t record = 0; (record = playable_division_next(nation, record));)
        if (playable_division_allowed(nation, record)) return;
    /* The optional division may have been disabled using the native switch. */
    mark(restricted, n, 0);
    restriction_count--;
}

/* The tail is indexed by the same database row numbers stored in the save. */
static const char tail_tag[] = "DIVSEL01";

uint32_t playable_divisions_tail_size(void)
{
    for (unsigned i = 0; i < sizeof restricted; i++)
        if (restricted[i]) return sizeof restricted + sizeof enabled + sizeof tail_tag - 1;
    return 0;
}

void playable_divisions_tail_write(uint8_t *out)
{
    memcpy(out, restricted, sizeof restricted);
    memcpy(out + sizeof restricted, enabled, sizeof enabled);
    memcpy(out + sizeof restricted + sizeof enabled, tail_tag, sizeof tail_tag - 1);
}

int playable_divisions_tail_read(const uint8_t *in, uint32_t size, uint32_t *base)
{
    unsigned tag_size = sizeof tail_tag - 1;
    unsigned tail_size = sizeof restricted + sizeof enabled + tag_size;
    *base = size;
    if (size < tag_size || memcmp(in + size - tag_size, tail_tag, tag_size)) return 1;
    if (size < tail_size) return 0;
    *base = size - tail_size;
    memcpy(restricted, in + *base, sizeof restricted);
    memcpy(enabled, in + *base + sizeof restricted, sizeof enabled);
    restriction_count = 0;
    for (unsigned n = 0; n < NATION_LIMIT; n++) restriction_count += marked(restricted, n);
    return 1;
}

int rt_playable_match_background(uint32_t fixture)
{
    if (!restriction_count) return 0;
    uint32_t home = rd32(g_mem, fixture + 0x1cu), away = rd32(g_mem, fixture + 0x20u);
    uint32_t record = rd32(g_mem, fixture + 0x14u);
    if (!home || !away || division_id(record) >= SEASON_COMP_LIMIT) return 0;
    uint32_t nation = rd32(g_mem, record + COMP_NATION);
    /* Preserve national/continental matches. Domestic cups with playable
     * teams still follow the native detail setting. */
    return nation && !playable_club_allowed(home) && !playable_club_allowed(away);
}
