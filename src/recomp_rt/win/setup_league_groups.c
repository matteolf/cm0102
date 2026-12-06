#include "win.h"
#include "playable_divisions.h"
#include "ui_strings.h"
#include "season.h"
#include "season_league_entries.h"
#include "season_domestic_catalog.h"
#include "season_intl.h"
#include <string.h>
#include <stdio.h>

enum {
    NATION_CONTINENT = 0x71u,
    CONTINENT_TABLE = 0xae23a4u,
    CONTINENT_COUNT = 0xae234cu,
    CONTINENT_SIZE = 0xc6u,
    SCREEN_MANAGER = 0xb74450u,
    CELL_BUTTON = 0x8040a0u,
    CONTINENT_ACTION = 0x7100u,
    CONTINENT_ACTION_COUNT = 32u,
    NATION_ACTION = 0x7200u,
    DIVISION_ACTION = 0x4000u,
    ONLY_ACTION = 0x5000u,
    DIVISION_ACTION_COUNT = 0x1000u,
    COMP_TABLE = 0xae23d0u,
    COMP_COUNT = 0xae2378u,
    COMP_SIZE = 0x6bu,
    COMP_NAME = 4u,
    COMP_SHORT_NAME = 0x38u,
    NATION_FLAGS = 0x11cu,
    SELECTED_COLOUR = 0xaebdd4u,
    LIGHT_COLOUR = 0xae3184u,
    GREY_COLOUR = 0xae317eu,
    TITLE_COLOUR = 0xaebdecu
};

static uint32_t expanded_continents;
static uint32_t heading_text;
static uint32_t expanded_nation;

void rt_setup_reset_league_groups(void)
{
    expanded_continents = 0;
    expanded_nation = 0;
}

int rt_setup_toggle_continent(uint32_t action)
{
    uint32_t index = (uint16_t)action - CONTINENT_ACTION;
    if (index >= CONTINENT_ACTION_COUNT || index >= rd32(g_mem, CONTINENT_COUNT))
        return 0;
    expanded_continents ^= UINT32_C(1) << index;
    return 1;
}

static uint32_t league_nation(uint8_t index)
{
    return rd32(g_mem, season_league_entry_address(index));
}

static uint32_t database_continent(uint32_t nation)
{
    if (!nation) return 0;
    uint32_t base = rd32(g_mem, CONTINENT_TABLE);
    uint32_t pointer = rd32(g_mem, nation + NATION_CONTINENT);
    if (!base || pointer < base) return 0;
    uint32_t offset = pointer - base;
    return offset % CONTINENT_SIZE == 0 &&
        offset / CONTINENT_SIZE < rd32(g_mem, CONTINENT_COUNT) ? pointer : 0;
}

static int league_confederation(uint8_t index, uint32_t nation)
{
    unsigned region = season_domestic_setup_region(index);
    const char *code = win_str(nation + 83u);
    /* Group by geography on this screen, including where a federation
     * plays in a different continent's football competitions. */
    if (!strncmp(code, "AUS", 3) || !strncmp(code, "GUM", 3) ||
        !strncmp(code, "NMI", 3) ||
        (region == SEASON_UPDATE_ASIA && !strncmp(code, "GUA", 3)))
        return SEASON_CONF_OCEANIA;
    if (!strncmp(code, "GUF", 3) || !strncmp(code, "GUY", 3) || !strncmp(code, "SUR", 3))
        return SEASON_CONF_SOUTH_AMERICA;
    if (!strncmp(code, "ARM", 3) || !strncmp(code, "AZE", 3) || !strncmp(code, "CYP", 3) ||
        !strncmp(code, "GEO", 3) || !strncmp(code, "ISR", 3) || !strncmp(code, "KAZ", 3))
        return SEASON_CONF_ASIA;

    switch (region) {
    case SEASON_UPDATE_AFRICA: return SEASON_CONF_AFRICA;
    case SEASON_UPDATE_ASIA: return SEASON_CONF_ASIA;
    case SEASON_UPDATE_EUROPE: return SEASON_CONF_EUROPE;
    case SEASON_UPDATE_NORTH_AMERICA: return SEASON_CONF_NORTH_AMERICA;
    case SEASON_UPDATE_OCEANIA: return SEASON_CONF_OCEANIA;
    case SEASON_UPDATE_SOUTH_AMERICA: return SEASON_CONF_SOUTH_AMERICA;
    }
    if (index < 8 || index >= SEASON_LEAGUE_ENTRY_COUNT) return -1;
    if (!strncmp(code, "JPN", 3) || !strncmp(code, "KOR", 3)) return SEASON_CONF_ASIA;
    if (!strncmp(code, "USA", 3)) return SEASON_CONF_NORTH_AMERICA;
    if (!strncmp(code, "ARG", 3) || !strncmp(code, "BRA", 3)) return SEASON_CONF_SOUTH_AMERICA;
    return -1; /* Unknown/localised codes retain the database continent. */
}

static uint32_t league_continent(uint8_t index, uint32_t nation)
{
    if (!nation) return 0;
    int conf = league_confederation(index, nation);
    if (conf >= 0) {
        uint32_t id = rd32(g_mem, 0x9cfa08u + 4u * (uint32_t)conf);
        uint32_t base = rd32(g_mem, CONTINENT_TABLE);
        uint32_t count = rd32(g_mem, CONTINENT_COUNT);
        for (uint32_t i = 0; base && i < count; i++) {
            uint32_t continent = base + i * CONTINENT_SIZE;
            if (rd32(g_mem, continent) == id) return continent;
        }
    }
    return database_continent(nation);
}

static uint32_t continent_order(uint8_t index)
{
    uint32_t nation = league_nation(index);
    if (!nation) return 0;
    uint32_t continent = league_continent(index, nation);
    return continent ? continent : UINT32_MAX;
}

/* Keep the original alphabetical order within a continent. The native
 * sorter regenerates its array for other screens. */
void rt_setup_group_leagues(uint32_t order)
{
    uint32_t count = rt_league_entry_count();
    if (!rd32(g_mem, 0xdd7118u)) {
        playable_divisions_scan((unsigned)season_start_year());
        for (uint32_t i = 0; i < count; i++)
            playable_division_validate(league_nation(g_mem[order + i]));
    }
    for (uint32_t i = 1; i < count; i++) {
        uint8_t index = g_mem[order + i];
        uint32_t key = continent_order(index);
        uint32_t j = i;
        while (j && continent_order(g_mem[order + j - 1]) > key) {
            g_mem[order + j] = g_mem[order + j - 1];
            j--;
        }
        g_mem[order + j] = index;
    }
}

/* Bit 31 tells the native loop to skip the nation without advancing the row. */
uint32_t rt_setup_continent_row(uint32_t order, uint32_t position,
                               uint32_t nation, uint32_t area, uint32_t row)
{
    uint32_t continent = league_continent(g_mem[order + position], nation);
    if (!continent || (int16_t)area < 0) return row;
    uint32_t index = (continent - rd32(g_mem, CONTINENT_TABLE)) / CONTINENT_SIZE;
    if (index >= CONTINENT_ACTION_COUNT) return row;
    int open = (expanded_continents & (UINT32_C(1) << index)) != 0;
    uint8_t previous = position ? g_mem[order + position - 1] : 0;
    if (!position || continent != league_continent(previous, league_nation(previous))) {
        if (!heading_text) heading_text = rt_alloc_zero(64);
        snprintf(win_str(heading_text), 64, "%c %.51s", open ? '-' : '+', win_str(continent + 4));
        uint32_t args[] = {area, 0, row, 1, 0, 1, 3, rd16(g_mem, TITLE_COLOUR),
                           heading_text, CONTINENT_ACTION + index, 0};
        Cpu saved = cpu;
        cpu.ecx = SCREEN_MANAGER;
        rt_callback(CELL_BUTTON, 11, args);
        if (rt_unwinding) return row;
        cpu = saved;
        row++;
    }
    return open ? row : row | UINT32_C(0x80000000);
}

static void league_cell(uint32_t area, unsigned column, unsigned row, unsigned font,
                        uint32_t colour, uint32_t style, const char *label, unsigned action)
{
    if (!heading_text) heading_text = rt_alloc_zero(64);
    snprintf(win_str(heading_text), 64, "%.62s", label);
    uint32_t args[] = {area, column, row, style, 0, column ? 12 : 1, font,
                       rd16(g_mem, colour), heading_text, action, 0};
    Cpu saved = cpu;
    cpu.ecx = SCREEN_MANAGER;
    rt_callback(CELL_BUTTON, 11, args);
    if (!rt_unwinding) cpu = saved;
}

int rt_setup_nation_heading(uint32_t order, unsigned position, uint32_t nation, uint32_t area, unsigned row)
{
    if ((int16_t)area < 0 || playable_divisions_count(nation) < 2) return 0;
    char label[64];
    snprintf(label, sizeof label, "%c %.51s", expanded_nation == nation ? '-' : '+', win_str(nation + 4));
    league_cell(area, 0, row, 3, g_mem[nation + NATION_FLAGS] ? TITLE_COLOUR : LIGHT_COLOUR,
                1, label, NATION_ACTION + g_mem[order + position]);
    return 1;
}

unsigned rt_setup_division_rows(uint32_t nation, uint32_t area, unsigned row)
{
    if (nation != expanded_nation || (int16_t)area < 0) return row;
    int selected = (g_mem[nation + NATION_FLAGS] & 2) != 0;
    uint32_t comps = rd32(g_mem, COMP_TABLE);
    for (uint32_t record = 0; !rt_unwinding && (record = playable_division_next(nation, record));) {
        unsigned id = (record - comps) / COMP_SIZE;
        int playable = selected && playable_division_allowed(nation, record);
        char label[64];
        const char *name = win_str(record + COMP_NAME);
        const char *short_name = win_str(record + COMP_SHORT_NAME);
        if (strnlen(name, 51) > 31 && *short_name && *short_name != ' ')
            snprintf(label, sizeof label, "    %.26s", short_name);
        else
            snprintf(label, sizeof label, "    %.51s", name);
        league_cell(area, 0, ++row, 2, LIGHT_COLOUR, 1, label, 0);
        if (!rt_unwinding)
            league_cell(area, 2, row, 2, playable ? SELECTED_COLOUR : GREY_COLOUR,
                        playable ? 0x801 : 1, playable ? ui_text("Playable", "Giocabile") :
                        ui_text("Background", "In background"), selected ? DIVISION_ACTION + id : 0);
        if (selected && !rt_unwinding)
            league_cell(area, 6, row, 2, LIGHT_COLOUR, 1, ui_text("Only this division", "Solo questa divisione"),
                        ONLY_ACTION + id);
    }
    return row;
}

int rt_setup_league_action(uint32_t action)
{
    unsigned id = (uint16_t)action;
    if (rt_setup_toggle_continent(id)) return 1;
    if (id >= NATION_ACTION && id - NATION_ACTION < rt_league_entry_count()) {
        uint32_t nation = league_nation((uint8_t)(id - NATION_ACTION));
        if (!nation || playable_divisions_count(nation) < 2) return 0;
        expanded_nation = expanded_nation == nation ? 0 : nation;
        return 1;
    }
    if (id < DIVISION_ACTION || id >= ONLY_ACTION + DIVISION_ACTION_COUNT) return 0;
    unsigned record_id = id & (DIVISION_ACTION_COUNT - 1);
    uint32_t base = rd32(g_mem, COMP_TABLE);
    if (base && record_id < rd32(g_mem, COMP_COUNT) && expanded_nation &&
        (g_mem[expanded_nation + NATION_FLAGS] & 2)) {
        uint32_t record = base + record_id * COMP_SIZE;
        playable_division_toggle(expanded_nation, record, id >= ONLY_ACTION);
    }
    return 1;
}
