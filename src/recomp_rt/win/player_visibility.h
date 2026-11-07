/* A real player's twelfth birthday is the earliest visible/selectable date.
 * Unknown dates and non-player staff retain the original behaviour. */
#ifndef GOLD_PLAYER_VISIBILITY_H
#define GOLD_PLAYER_VISIBILITY_H
#include "../rt.h"

static inline int player_visibility_leap(int year)
{ return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0); }

static inline int player_is_visible(uint32_t staff)
{
    uint32_t base = rd32(g_mem, 0xae23bcu), count = rd32(g_mem, 0xae2364u);
    /* Virtual players and unrelated pointers must keep their own validation. */
    if (!base || staff < base || (staff - base) % 110u ||
        (staff - base) / 110u >= count) return 1;
    uint32_t player = rd32(g_mem, staff + 0x61u);
    /* Historical intake reserves blank people, not active unemployed staff.
     * The original staff search accepts their allocated non-player data (+0x69).
     * Hide only our tagged dormant rows; admission clears the tag and sets type 2. */
    if (g_mem[staff + 0x5fu] == 6 && g_mem[staff + 0x6du] == 0xbd &&
        !rd32(g_mem, staff + 0x39u) && !player) return 0;
    if (!player || player == UINT32_MAX) return 1;
    int year = rd16(g_mem, 0xae2c92u), day = (int16_t)rd16(g_mem, 0xae2c90u);
    int born = rd16(g_mem, staff + 0x12u), birthday = (int16_t)rd16(g_mem, staff + 0x10u);
    if (year < 1901 || year > 9999 || day < 0 || day >= 365 + player_visibility_leap(year) ||
        born < 1901 || born > 9999 || birthday < 0 || birthday >= 365 + player_visibility_leap(born)) return 1;
    if (year - born != 12) return year - born > 12;
    /* Stored dates use zero-based day-of-year. Translate a leap birth date
     * to this year; 29 February reaches the age on 28 February in a common year. */
    if (player_visibility_leap(born) && !player_visibility_leap(year) && birthday >= 59) --birthday;
    else if (!player_visibility_leap(born) && player_visibility_leap(year) && birthday >= 59) ++birthday;
    return day >= birthday;
}

static inline int player_id_is_visible(uint32_t id)
{
    uint32_t base = rd32(g_mem, 0xae23bcu), n = rd32(g_mem, 0xae2364u);
    return !base || id >= n || player_is_visible(base + id * 110u);
}
#endif
