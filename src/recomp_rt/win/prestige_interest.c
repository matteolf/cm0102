/* Gold transfer interest, separate from Nick's Patcher.
 * Original 0x846920 takes (staff, club, check_wages, mode, squad_status,
 * out_reasons), returns an x87 float and ret 0x18 (0x846c70..0x846c8a).
 * Staff player pointer: 0x84699e (+0x61). Current employer +0x39 is read
 * by 0x6908ac. Club reputation is signed 16-bit +0x80 (0x526afd).
 * Only the returned willingness is raised; no contract or bid is written.
 */
#include "../rt.h"
#include "options.h"

static int table_row(uint32_t at, uint32_t base, uint32_t count, uint32_t size)
{
    return base && at >= base && (at-base)%size == 0 && (at-base)/size < count;
}
int prestige_interest_eligible(uint32_t staff, uint32_t club)
{
    if (!options_bool(OPT_PRESTIGE_INTEREST)) return 0;
    uint32_t sb=rd32(g_mem,0xae23bcu), sn=rd32(g_mem,0xae2364u);
    uint32_t cb=rd32(g_mem,0xae23b4u), cn=rd32(g_mem,0xae235cu);
    if (!table_row(staff,sb,sn,110) || !table_row(club,cb,cn,0x245)) return 0;
    uint32_t player=rd32(g_mem,staff+0x61), current=rd32(g_mem,staff+0x39);
    if (!player || player==UINT32_MAX || !table_row(current,cb,cn,0x245) || current==club) return 0;
    return (int16_t)rd16(g_mem,club+0x80) > (int16_t)rd16(g_mem,current+0x80);
}
void o_00846920(void);
RT_WRAP(00846920, gold_prestige_interest)
{
    uint32_t staff=rt_arg(0), club=rt_arg(1), reasons=rt_arg(5);
    int interested=prestige_interest_eligible(staff,club);
    o_00846920();
    if (rt_unwinding) return;
    if (interested && ST(0)<3.5) {
        ST(0)=3.5; /* original strong-interest constant at 0x968e38 */
        if (reasons) wr32(g_mem,reasons,0);
    }
}
