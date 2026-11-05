/* The original general squad renderer uses four cells per player, twice.
 * Preserve all its formatting and data; extend its weights to three groups.
 * Original sites: 0x456938..0x45696e (weights), 0x459a22/0x459a3a
 * (area), 0x45c013..0x45c019 (advance group). */
#include "win.h"
#include "options.h"
static uint32_t weights;
uint32_t rt_squad_three_enabled(void)
{
    return options_bool(OPT_THREE_COLUMN_SQUADS);
}
uint32_t rt_squad_three_weights(uint32_t original)
{
    if (!rt_squad_three_enabled()) return original;
    if (!weights) weights = rt_alloc_zero(12);
    for (uint32_t i = 0; i < 12; i++)
        wr8(g_mem, weights + i, rd8(g_mem, original + i % 4));
    return weights;
}
