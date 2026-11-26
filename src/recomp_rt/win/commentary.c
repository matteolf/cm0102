/* Faster commentary (#31): a sixth commentary speed, "Fastest", twice as fast as Very Fast.
 *
 * The speed is a percentage of each line's delay: Very Fast 20, Fast 55, Medium 90, Slow 125,
 * Very Slow 150. The human manager record keeps it (+0x9ad2, getter 0x5fcff0, setter 0x5fd100) and the
 * match screen build copies it into the match (byte +0x2db0, 0x719c4e). The line delay is
 * line_delay * speed / 100 (0x6d8bc7 in 0x6d7b00). The match input 0x71a240 stores the data of any item
 * with action id 0xc, so an item with data 10 needs no input code.
 * See docs/research/2026-10-15-commentary-speed-inventory.md.
 *
 * The runtime adds the item "Fastest" (data 10) above Very Fast in the speed popup. The original skips
 * an extra pause after special events only at Very Fast (0x6b5686 in the commentary step 0x6b55c0), so
 * a checked translation of that comparison accepts both 10 and 20 without changing the stored speed.
 *
 * In the original the speed already changes how often other matches of the day step while a line
 * waits, so the match result depends on the speed at every speed. Fastest does the same, no more. */
#include "win.h"
#include "options.h"
#include <stdio.h>
#include <stdlib.h>

#include <string.h>

extern const uint32_t rt_site_speed_very_fast;

#define WIDGET_CREATE 0x55f990u
#define SPEED_GET 0x5fcff0u          /* thiscall on [HUMANS], (manager or 0 for the current one) */
#define HUMANS 0xb63c98u
#define MATCH_SPEED 0x2db0u
#define FASTEST 10
#define VERY_FAST 20

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }
uint32_t rt_commentary_fixed(uint32_t native)
{
    int speed = atoi(options_string(OPT_COMMENTARY_SPEED));
    return speed == 10 || speed == 20 || speed == 55 || speed == 90 || speed == 125 || speed == 150 ? (uint32_t)speed : native;
}
static int preference(void)
{
    int speed = (int)rt_commentary_fixed((uint32_t)atoi(options_string(OPT_COMMENTARY_SPEED)));
    return speed == 10 || speed == 20 || speed == 55 || speed == 90 || speed == 125 || speed == 150 ? speed : 0;
}
/* Pure host helper for checked constructor/build instruction hooks. */
uint32_t rt_commentary_speed(uint32_t native)
{
    int speed = preference();
    return speed ? (uint32_t)speed : native;
}
static void apply(uint32_t match, const char *source)
{
    int speed = preference();
    if (!rt_unwinding && readable(match) && speed && g_mem[match + MATCH_SPEED] != speed) {
        fprintf(stderr, "recomp: commentary speed restored: match=%08x old=%u selected=%d source=%s\n",
                match, g_mem[match + MATCH_SPEED], speed, source);
        g_mem[match + MATCH_SPEED] = (uint8_t)speed;
    }
}

/* The Very Fast item create: create the Fastest item first, with the same arguments except the text,
 * the data and the current-item style. */
void commentary_widget_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_speed_very_fast) return;
    uint32_t args[18];
    for (int i = 0; i < 18; i++) args[i] = rt_arg(i);
    static uint32_t text;
    if (!text) text = rt_alloc_str("  Fastest");
    Cpu saved = cpu;
    uint32_t zero[1] = {0};
    cpu.ecx = rd32(g_mem, HUMANS);
    int current = (int16_t)rt_callback(SPEED_GET, 1, zero) == FASTEST;
    cpu = saved;
    args[0] = current ? 0x2002 : 2;
    args[13] = text;
    args[16] = FASTEST;
    rt_callback(WIDGET_CREATE, 18, args);
    cpu = saved;
}

void o_005fcff0(void);
void o_006b55c0(void);
void o_006d7b00(void);

/* Native preparation passes an explicit human pointer; screen rebuilds use zero.
 * Both forms must see the same local preference. Other human reads stay native. */
RT_WRAP(005fcff0, speed_get)
{
    uint32_t human = rt_arg(0);
    int slot = (int16_t)rd16(g_mem, 0xb77c7au);
    int current_manager = !human || (slot >= 0 && slot < 16 &&
        human == rd32(g_mem, 0xb74c26u + (uint32_t)slot * 0x300u));
    o_005fcff0();
    int speed = preference();
    if (!rt_unwinding && current_manager && speed) cpu.eax = (cpu.eax & 0xffff0000u) | (uint32_t)speed;
}

/* Called only at the explicit speed-item write, 0x71a3d5. Automatic
 * synchronization and screen rebuilds cannot overwrite this preference. */
void rt_commentary_choose(uint32_t speed)
{
    speed &= 0xffu;
    if (speed == 10 || speed == 20 || speed == 55 || speed == 90 || speed == 125 || speed == 150) {
        char value[16];
        snprintf(value, sizeof value, "%u", speed);
        if (strcmp(options_string(OPT_COMMENTARY_SPEED), value)) {
            int result = options_set(OPT_COMMENTARY_SPEED, value);
            fprintf(stderr, "recomp: commentary speed selected: %u; settings=%s\n", speed, result > 0 ? "saved" : "memory-only");
        }
    }
}

/* 0x6b55f5 reads the active human game context (+0x57), then 0x6b5669
 * reads that context's current commentary object (+0x8f7a). Do not cache it:
 * tactics/halftime/next match may replace it without another screen-copy call. */
RT_WRAP(006b55c0, commentary_step)
{
    win_game_work();
    uint32_t human_game = rt_arg(0);
    if (readable(human_game)) {
        uint32_t context = rd32(g_mem, human_game + 0x57u);
        if (readable(context)) apply(rd32(g_mem, context + 0x8f7au), "match-step");
    }
    o_006b55c0();
}

/* 0x6d7b14 takes the commentary object from ECX. Restore the setting at the
 * consumer as well, including a line shown without an enclosing match step. */
RT_WRAP(006d7b00, commentary_line)
{
    apply(cpu.ecx, "commentary-line");
    o_006d7b00();
}
