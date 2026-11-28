#include "win.h"
#include "season_league_entries.h"

enum {
    NATION_CONTINENT = 0x71u,
    CONTINENT_TABLE = 0xae23a4u,
    CONTINENT_COUNT = 0xae234cu,
    CONTINENT_SIZE = 0xc6u,
    SCREEN_MANAGER = 0xb74450u,
    CELL_LABEL = 0x804100u,
    TITLE_COLOUR = 0xaebdecu
};

static uint32_t league_nation(uint8_t index)
{
    return rd32(g_mem, season_league_entry_address(index));
}

static uint32_t nation_continent(uint32_t nation)
{
    if (!nation) return 0;
    uint32_t base = rd32(g_mem, CONTINENT_TABLE);
    uint32_t pointer = rd32(g_mem, nation + NATION_CONTINENT);
    if (!base || pointer < base) return 0;
    uint32_t offset = pointer - base;
    return offset % CONTINENT_SIZE == 0 &&
        offset / CONTINENT_SIZE < rd32(g_mem, CONTINENT_COUNT) ? pointer : 0;
}

static uint32_t continent_order(uint8_t index)
{
    uint32_t nation = league_nation(index);
    if (!nation) return 0;
    uint32_t continent = nation_continent(nation);
    return continent ? continent : UINT32_MAX;
}

/* Keep the original alphabetical order within a continent. The native
 * sorter regenerates its array for other screens. */
void rt_setup_group_leagues(uint32_t order)
{
    uint32_t count = rt_league_entry_count();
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

uint32_t rt_setup_continent_heading(uint32_t order, uint32_t position,
                                    uint32_t nation, uint32_t area, uint32_t row)
{
    uint32_t continent = nation_continent(nation);
    if (!continent || (int16_t)area < 0) return row;
    if (position && continent == nation_continent(league_nation(g_mem[order + position - 1])))
        return row;
    uint32_t args[] = {area, 0, row, 1, 0, 1, 3, rd16(g_mem, TITLE_COLOUR), continent + 4};
    Cpu saved = cpu;
    cpu.ecx = SCREEN_MANAGER;
    rt_callback(CELL_LABEL, 9, args);
    if (rt_unwinding) return row;
    cpu = saved;
    return row + 1;
}
