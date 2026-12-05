#include "win.h"
#include "season_change.h"
#include "season_comps.h"
#include "season_league_entries.h"
#include "season_pyramid.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_OBJECTS 0xadadfcu          /* g_comp_object_table */
#define F_RELEGATE_TO 0x006831a0u       /* thiscall (club, record, 1) ret 0xc: the club's division becomes record */
#define F_PROMOTE_TO 0x006830b0u        /* thiscall (club, record, 1): as 0x64230c */
#define F_LEAGUE_ROW 0x006826d0u        /* League::get_table_row, thiscall (index) */
#define ROW_STATUS 0x37u
#define STATUS_DOWN 3

typedef struct {
    int entry;
    const char *lower, *upper;
    int slot;
} PyramidLink;

#define PYRAMID_GROUP(entry, key, title, record) static const char key[] = record;
#define PYRAMID_LINK(entry, lower, upper, slot)
#define PYRAMID_RESERVE(entry, name)
#include "season_pyramid_profiles.inc"
#undef PYRAMID_GROUP
#undef PYRAMID_LINK
#undef PYRAMID_RESERVE

#define PYRAMID_GROUP(entry, key, title, record)
#define PYRAMID_LINK(entry, lower, upper, slot) {entry, lower, upper, slot},
#define PYRAMID_RESERVE(entry, name)
static const PyramidLink links[] = {
#include "season_pyramid_profiles.inc"
};
#undef PYRAMID_LINK
#define PYRAMID_LINK(entry, lower, upper, slot)
#undef PYRAMID_RESERVE
#define PYRAMID_RESERVE(entry, name) {entry, name},
static const struct {
    int entry;
    const char *name;
} reserves[] = {
#include "season_pyramid_profiles.inc"
};
#undef PYRAMID_GROUP
#undef PYRAMID_LINK
#undef PYRAMID_RESERVE

#define LINK_COUNT (sizeof links / sizeof *links)

int season_pyramid_places(uint32_t record, int *promotion)
{
    const char *name = season_change_data_name(record);
    int entry = season_pyramid_group_entry(record);
    int feeders = 0;
    *promotion = 0;
    if (entry < 0 || !name) return 0;
    for (size_t i = 0; i < LINK_COUNT; i++) {
        if (links[i].entry != entry) continue;
        if (!strcmp(name, links[i].lower)) *promotion = 1;
        if (!strcmp(name, links[i].upper) && feeders <= links[i].slot)
            feeders = links[i].slot + 1;
    }
    return feeders;
}

int season_pyramid_reserve(uint32_t club)
{
    int entry = season_pyramid_group_entry(rd32(g_mem, club + 0x57));
    if (entry < 0) return 0;
    const char *name = win_str(club + 4);
    for (size_t i = 0; i < sizeof reserves / sizeof *reserves; i++)
        if (reserves[i].entry == entry && !strcmp(name, reserves[i].name)) return 1;
    return 0;
}

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t row_club(uint32_t league, int i, int *status)
{
    uint32_t a[1] = {(uint32_t)i};
    uint32_t row = call_this(F_LEAGUE_ROW, league, 1, a);
    if (rt_unwinding || !readable(row)) return 0;
    if (status) *status = g_mem[row + ROW_STATUS];
    return rd32(g_mem, row);
}

static int row_points(uint32_t league, int k)
{
    uint32_t a[1] = {(uint32_t)k};
    uint32_t row = call_this(F_LEAGUE_ROW, league, 1, a);
    if (rt_unwinding || !readable(row)) return -1;
    return (int16_t)rd16(g_mem, row + 14u * rd32(g_mem, league + 0xad) + 0x19);
}

static uint32_t finished_league(const char *name, int year)
{
    uint32_t record = season_comps_record(name);
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (!record || !readable(table)) return 0;
    uint32_t id = rd32(g_mem, record);
    if (id >= rd32(g_mem, 0xadadf8u)) return 0;
    uint32_t league = rd32(g_mem, table + 4u * id);
    if (!readable(league) || rd32(g_mem, league + 4) != record ||
        (int16_t)rd16(g_mem, league + 0x40) != year) return 0;
    const uint32_t args[] = {1, 0};
    return (call_this(0x689ad0u, league, 2, args) & 0xffu) && !rt_unwinding ? league : 0;
}

typedef struct {
    uint32_t promoted, relegated, lower, upper;
} AmateurExchange;

static void amateur_exchange(const PyramidLink *link, uint32_t nation, int year, AmateurExchange moves[2])
{
    uint32_t lower = finished_league(link->lower, year);
    if (!lower) return;
    uint32_t upper = finished_league(link->upper, year);
    if (!upper) return;

    int slot = link->slot;
    int lower_count = rd16(g_mem, lower + 0x3e), upper_count = rd16(g_mem, upper + 0x3e);
    if (lower_count < 3 || lower_count > 60 || upper_count < 3 + slot || upper_count > 60) return;
    uint32_t lower_record = rd32(g_mem, lower + 4), upper_record = rd32(g_mem, upper + 4);
    if (rd32(g_mem, lower_record + 0x5du) != nation ||
        rd32(g_mem, upper_record + 0x5du) != nation) return;
    int promotion;
    int lower_feeders = season_pyramid_places(lower_record, &promotion);
    int upper_feeders = season_pyramid_places(upper_record, &promotion);
    int postseason = (int32_t)rd32(g_mem, lower + 0x30) >= 0 && rd32(g_mem, lower + 0x2c) &&
                     (int32_t)rd32(g_mem, upper + 0x30) >= 0 && rd32(g_mem, upper + 0x2c);
    int limit = postseason ? lower_count - 2 * lower_feeders - !!lower_feeders : lower_count;
    uint32_t champion = 0, playoff_winner = 0;
    int champion_points = 0, eligible = 0;
    for (int place = 0; place < limit && eligible < 5 && !rt_unwinding; place++) {
        int status = 0;
        uint32_t club = row_club(lower, place, &status);
        if (!readable(club) || rd32(g_mem, club + 0x57) != lower_record) return;
        if (season_pyramid_reserve(club)) continue;
        if (++eligible == 1) {
            champion = club;
            if (!postseason) champion_points = row_points(lower, place);
        } else if (!postseason) {
            if (row_points(lower, place) == champion_points) return;
            break;
        } else if (status == 0) {
            playoff_winner = club;
        }
    }
    if (!champion || rt_unwinding) return;
    int last = upper_count - 1;
    int first_down = last - (postseason && slot ? 2 * slot - 1 : slot);
    uint32_t relegated = row_club(upper, first_down, NULL);
    if (!readable(relegated) || rd32(g_mem, relegated + 0x57) != upper_record) return;
    moves[0] = (AmateurExchange){champion, relegated, lower_record, upper_record};
    if (!playoff_winner || rt_unwinding) return;

    uint32_t second = 0;
    if (slot) {
        second = row_club(upper, last - 2 * slot, NULL);
    } else {
        int playout = upper_count - 2 * upper_feeders - 1;
        for (int k = playout; k <= playout + 1 && !rt_unwinding; k++) {
            int status = 0;
            uint32_t club = row_club(upper, k, &status);
            if (status == STATUS_DOWN) second = club;
        }
    }
    if (!rt_unwinding && readable(second) && rd32(g_mem, second + 0x57) == upper_record)
        moves[1] = (AmateurExchange){playoff_winner, second, lower_record, upper_record};
}

static int distinct_move(const AmateurExchange *moves, size_t count, AmateurExchange move)
{
    if (move.promoted == move.relegated) return 0;
    for (size_t i = 0; i < count; i++) {
        if (move.promoted == moves[i].promoted || move.promoted == moves[i].relegated ||
            move.relegated == moves[i].promoted || move.relegated == moves[i].relegated)
            return 0;
    }
    return 1;
}

static void apply_move(uint32_t anchor, AmateurExchange move,
                       void (*relegate)(uint32_t, uint32_t, uint32_t))
{
    if (relegate) {
        relegate(anchor, move.relegated, move.lower);
    } else {
        uint32_t down[] = {move.relegated, move.lower, 1};
        call_this(F_RELEGATE_TO, anchor, 3, down);
    }
    uint32_t up[] = {move.promoted, move.upper, 1};
    if (!rt_unwinding) call_this(F_PROMOTE_TO, anchor, 3, up);
}

void season_pyramid_exchange(int entry, uint32_t anchor)
{
    if (entry < 0 || (unsigned)entry >= rt_league_entry_count() || !readable(anchor)) return;
    uint32_t nation = rd32(g_mem, season_league_entry_address((unsigned)entry));
    if (!readable(nation)) return;
    int year = (int16_t)rd16(g_mem, anchor + 0x40);
    AmateurExchange moves[2 * (LINK_COUNT)] = {0};
    size_t count = 0;
    for (size_t i = 0; i < LINK_COUNT && !rt_unwinding; i++) {
        if (links[i].entry != entry) continue;
        AmateurExchange pair[2] = {0};
        amateur_exchange(&links[i], nation, year, pair);
        for (size_t k = 0; k < 2 && pair[k].promoted; k++) {
            AmateurExchange move = pair[k];
            if (distinct_move(moves, count, move)) moves[count++] = move;
        }
    }
    /* Apply only after reading all final standings, so incoming clubs do not
     * affect the choices for any other level in the same summer. */
    for (size_t i = 0; i < count && !rt_unwinding; i++) {
        AmateurExchange move = moves[i];
        apply_move(anchor, move, NULL);
        if (!rt_unwinding)
            fprintf(stderr, "recomp: amateur exchange for %d: %s to %s\n", year, season_change_data_name(move.lower), season_change_data_name(move.upper));
    }
}

/* A postseason result must name a club from this edition's league table.
 * The club's current division alone also matches stale or undrawn clubs. */
static uint32_t resolve_qualifier(uint32_t league, const uint32_t *selected)
{
    if (!selected) return row_club(league, 0, NULL);
    unsigned clubs = rd16(g_mem, league + 0x3e);
    if (!readable(*selected) || clubs > 60 || season_pyramid_reserve(*selected)) return 0;
    for (unsigned place = 0; place < clubs && !rt_unwinding; place++)
        if (row_club(league, (int)place, NULL) == *selected) return *selected;
    return 0;
}

static int plan_qualifiers(int entry, uint32_t nation, int year,
                          const SeasonPyramidNationalGroup *group,
                          AmateurExchange *moves, size_t *used)
{
    uint32_t league = group->league;
    if (!readable(league) || (int16_t)rd16(g_mem, league + 0x40) != year) return 0;
    uint32_t upper = rd32(g_mem, league + 4);
    if (!readable(upper) || rd32(g_mem, upper + 0x5du) != nation) return 0;
    unsigned clubs = rd16(g_mem, league + 0x3e);
    if (clubs < group->count || clubs > 60) return 0;

    size_t feeder = 0;
    for (unsigned row = 0; row < clubs; row++) {
        int status;
        uint32_t relegated = row_club(league, (int)row, &status);
        if (!readable(relegated)) return 0;
        if (status != STATUS_DOWN) continue;
        if (feeder == group->count || rd32(g_mem, relegated + 0x57) != upper) return 0;

        uint32_t lower_league = finished_league(group->feeders[feeder], year);
        if (!lower_league || !rd16(g_mem, lower_league + 0x3e)) return 0;
        uint32_t lower = rd32(g_mem, lower_league + 4);
        uint32_t qualifier = resolve_qualifier(lower_league, group->qualifiers ? &group->qualifiers[feeder] : NULL);
        feeder++;
        AmateurExchange move = {qualifier, relegated, lower, upper};
        if (season_pyramid_group_entry(lower) != entry || rd32(g_mem, lower + 0x5du) != nation || lower == upper ||
            !readable(qualifier) || rd32(g_mem, qualifier + 0x57) != lower ||
            !distinct_move(moves, *used, move)) return 0;
        moves[(*used)++] = move;
    }
    return feeder == group->count;
}

int season_pyramid_exchange_qualified(int entry, uint32_t anchor,
                                     const SeasonPyramidNationalGroup *groups, size_t count,
                                     void (*relegate)(uint32_t, uint32_t, uint32_t))
{
    if (entry < 0 || (unsigned)entry >= rt_league_entry_count() || !readable(anchor)) return 0;
    uint32_t nation = rd32(g_mem, season_league_entry_address((unsigned)entry));
    if (!readable(nation)) return 0;

    size_t total = 0;
    for (size_t i = 0; i < count; i++) {
        if (!groups[i].feeders || !groups[i].count || groups[i].count > 60 ||
            groups[i].count > SIZE_MAX - total) return 0;
        total += groups[i].count;
    }
    if (!total || total > SIZE_MAX / sizeof(AmateurExchange)) return 0;
    AmateurExchange *moves = calloc(total, sizeof *moves);
    if (!moves) return 0;
    int year = (int16_t)rd16(g_mem, anchor + 0x40);
    size_t used = 0;
    int ready = 1;
    for (size_t i = 0; i < count && ready; i++)
        ready = plan_qualifiers(entry, nation, year, &groups[i], moves, &used);
    if (ready) {
        for (size_t i = 0; i < used && !rt_unwinding; i++) apply_move(anchor, moves[i], relegate);
        if (!rt_unwinding)
            fprintf(stderr, "recomp: pyramid: %zu clubs promoted and %zu clubs relegated for %d (entry %d)\n",
                    used, used, year, entry);
    }
    free(moves);
    return ready;
}
