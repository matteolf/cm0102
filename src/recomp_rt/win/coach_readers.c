/* The original fallback assistant query 0x600e90 returns an existing assistant
 * immediately, otherwise the coach with the highest signed non-player current
 * reputation (+0x0a). Extend only that scalar search; no caller buffer grows. */
#include "../rt.h"

void o_00600e90(void);

RT_WRAP(00600e90, extended_coach_fallback)
{
    uint32_t club = rt_arg(0);
    o_00600e90();
    if (rt_unwinding || !club || rd32(g_mem, club + 0xd3)) return;
    uint32_t best = cpu.eax, data = rt_club_coach_data(club, 0), cap = rt_club_coach_capacity(club);
    for (uint32_t i = 0; i < cap; i++) {
        uint32_t staff = rd32(g_mem, data + i * 4);
        if (!staff) continue;
        uint32_t attributes = rd32(g_mem, staff + 0x69);
        if (!attributes) continue;
        uint32_t old = best ? rd32(g_mem, best + 0x69) : 0;
        if (!best || (old && (int16_t)rd16(g_mem, attributes + 0xa) > (int16_t)rd16(g_mem, old + 0xa)))
            best = staff;
    }
    cpu.eax = best;
}
