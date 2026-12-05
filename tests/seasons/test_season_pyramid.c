#include "win.h"
#include "season_league_entries.h"
#include "season_pyramid.h"

#include <stdio.h>
#include <stdlib.h>

enum { NATION = 0x10000, RECORDS = 0x11000, OBJECTS = 0x12000, ROWS = 0x14000,
       CLUBS = 0x20000, TABLE = 0x18000, YEAR = 2026 };
static const char *const names[] = {
    "Italian Terza Categoria Pistoia Group A",
    "Italian Seconda Categoria Toscana Group C",
    "Italian Serie D Group A",
    "Italian Serie C1/A",
    "Italian Serie D Group B",
};
enum { THIRD, SECOND, D_A, C_A, D_B };
uint8_t *g_mem;
Cpu cpu;
int rt_unwinding;
static int moves, relegations, incomplete = -1;

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "%s\n", message);
        exit(1);
    }
}

static uint32_t record(unsigned league) { return RECORDS + 0x100 * league; }
static uint32_t object(unsigned league) { return OBJECTS + 0x100 * league; }
static uint32_t club(unsigned league, unsigned place) { return CLUBS + 0x1000 * league + 0x100 * place; }
static uint32_t row(unsigned league, unsigned place) { return ROWS + 0x400 * league + 0x40 * place; }
static uint32_t division(uint32_t team) { return rd32(g_mem, team + 0x57); }

const char *season_change_data_name(uint32_t rec)
{
    for (unsigned i = 0; i < sizeof names / sizeof *names; i++)
        if (rec == record(i)) return names[i];
    return NULL;
}

uint32_t season_comps_record(const char *name)
{
    for (unsigned i = 0; i < sizeof names / sizeof *names; i++)
        if (!strcmp(name, names[i])) return record(i);
    return 0;
}

int season_pyramid_group_entry(uint32_t rec)
{
    return rec != record(C_A) && season_change_data_name(rec) ? SEASON_LEAGUE_ENTRY_ITALY : -1;
}

uint32_t rt_league_entry_count(void) { return SEASON_LEAGUE_ENTRY_COUNT; }

uint32_t rt_callback(uint32_t target, int nargs, const uint32_t *args)
{
    unsigned league = (cpu.ecx - OBJECTS) / 0x100;
    switch (target) {
    case 0x689ad0: return (int)league != incomplete;
    case 0x6826d0: return row(league, args[0]);
    case 0x6830b0:
    case 0x6831a0:
        check(nargs == 3 && args[2] == 1, "Invalid division move");
        wr32(g_mem, args[0] + 0x57, args[1]);
        moves++;
        return 0;
    default:
        check(0, "Unexpected game callback");
        return 0;
    }
}

static void relegate(uint32_t anchor, uint32_t team, uint32_t destination)
{
    check(anchor == object(C_A), "Wrong national anchor");
    wr32(g_mem, team + 0x57, destination);
    relegations++;
}

static void make_league(unsigned league, unsigned teams)
{
    wr32(g_mem, record(league), league);
    wr32(g_mem, record(league) + 0x5d, NATION);
    wr32(g_mem, TABLE + 4 * league, object(league));
    wr32(g_mem, object(league) + 4, record(league));
    wr16(g_mem, object(league) + 0x3e, (uint16_t)teams);
    wr16(g_mem, object(league) + 0x40, YEAR);
    for (unsigned place = 0; place < teams; place++) {
        wr32(g_mem, row(league, place), club(league, place));
        wr16(g_mem, row(league, place) + 0x19, (uint16_t)(teams - place));
        wr32(g_mem, club(league, place) + 0x57, record(league));
    }
}

int main(void)
{
    g_mem = calloc(1, SEASON_LEAGUE_STORAGE_END);
    check(g_mem != NULL, "Could not allocate virtual game memory");
    wr32(g_mem, season_league_entry_address(SEASON_LEAGUE_ENTRY_ITALY), NATION);
    wr32(g_mem, 0xadadfcu, TABLE);
    wr32(g_mem, 0xadadf8u, sizeof names / sizeof *names);
    for (unsigned i = 0; i < sizeof names / sizeof *names; i++) make_league(i, 3);

    int promotion;
    check(season_pyramid_places(record(SECOND), &promotion) == 2 && promotion,
          "The Tuscan receiving group should have two feeders and one destination");
    strcpy(win_str(club(THIRD, 0) + 4), "LARCIANESE U21");
    incomplete = THIRD;
    season_pyramid_exchange(SEASON_LEAGUE_ENTRY_ITALY, object(C_A));
    check(moves == 0, "An unfinished regional league exchanged clubs");
    incomplete = -1;
    season_pyramid_exchange(SEASON_LEAGUE_ENTRY_ITALY, object(C_A));
    check(moves == 2 && division(club(THIRD, 1)) == record(SECOND) &&
          division(club(SECOND, 2)) == record(THIRD) && division(club(THIRD, 0)) == record(THIRD),
          "The regional exchange should move only the eligible champion and the relegated club");

    make_league(THIRD, 6);
    make_league(SECOND, 10);
    wr32(g_mem, object(THIRD) + 0x2c, 1);
    wr32(g_mem, object(SECOND) + 0x2c, 2);
    for (unsigned i = 0; i < 6; i++) g_mem[row(THIRD, i) + 0x37] = 0xff;
    g_mem[row(THIRD, 3) + 0x37] = 0;
    g_mem[row(SECOND, 6) + 0x37] = 3;
    season_pyramid_exchange(SEASON_LEAGUE_ENTRY_ITALY, object(C_A));
    check(moves == 6 && division(club(THIRD, 1)) == record(SECOND) &&
          division(club(THIRD, 3)) == record(SECOND) &&
          division(club(SECOND, 9)) == record(THIRD) && division(club(SECOND, 6)) == record(THIRD),
          "Postseason results should add a second balanced exchange");

    g_mem[row(C_A, 1) + 0x37] = 3;
    g_mem[row(C_A, 2) + 0x37] = 3;
    const char *const feeders[] = {names[D_A], names[D_B]};
    const SeasonPyramidNationalGroup band = {object(C_A), feeders, 2, NULL};
    incomplete = D_B;
    check(!season_pyramid_exchange_qualified(SEASON_LEAGUE_ENTRY_ITALY, object(C_A), &band, 1, relegate) &&
          moves == 6 && relegations == 0, "The national exchange should fall back before moving any club");
    incomplete = -1;
    check(season_pyramid_exchange_qualified(SEASON_LEAGUE_ENTRY_ITALY, object(C_A), &band, 1, relegate) &&
          moves == 8 && relegations == 2 &&
          division(club(D_A, 0)) == record(C_A) && division(club(D_B, 0)) == record(C_A) &&
          division(club(C_A, 1)) == record(D_A) && division(club(C_A, 2)) == record(D_B),
          "The national exchange should pair champions and relegated clubs by feeder order");

    make_league(C_A, 3);
    make_league(D_A, 3);
    make_league(D_B, 3);
    g_mem[row(C_A, 1) + 0x37] = 3;
    g_mem[row(C_A, 2) + 0x37] = 3;
    uint32_t qualifiers[] = {club(D_A, 1), club(D_A, 2)};
    const SeasonPyramidNationalGroup playoff_band = {object(C_A), feeders, 2, qualifiers};
    check(!season_pyramid_exchange_qualified(SEASON_LEAGUE_ENTRY_ITALY, object(C_A), &playoff_band, 1, relegate) &&
          moves == 8 && relegations == 2, "A qualifier from the wrong feeder must reject every move");
    qualifiers[1] = club(D_B, 2);
    check(season_pyramid_exchange_qualified(SEASON_LEAGUE_ENTRY_ITALY, object(C_A), &playoff_band, 1, relegate) &&
          moves == 10 && relegations == 4 &&
          division(club(D_A, 1)) == record(C_A) && division(club(D_B, 2)) == record(C_A) &&
          division(club(D_A, 0)) == record(D_A) && division(club(D_B, 0)) == record(D_B),
          "Explicit qualifiers should be promoted in place of the first-place clubs");

    free(g_mem);
    return 0;
}
