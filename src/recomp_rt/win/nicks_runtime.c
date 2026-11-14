/* Nick Patcher.cs CurrencyInflationChanger and GiveMoreOptionsInOfferDropDownV2.
 * 0x43f7f0 sets the currency conversion globals. Upstream returns through its
 * trampoline then multiplies the double at 0xad9cb8. This wrap does the same.
 * The offer table replaces the upstream embedded-code data at 0x8e9820; the
 * Gold keeps it in a separate buffer so disabling never changes code memory.
 */
#include "../rt.h"
#include "../rt_host.h"
#include "options.h"
uint32_t rt_nick_bid_table(void)
{
    static uint32_t table;
    static const uint32_t values[]={0,100000,500000,1000000,5000000,15000000,
        30000000,50000000,75000000,100000000,125000000,150000000,175000000};
    if (!table) table=rt_alloc_zero(sizeof values);
    for (unsigned i=0;i<sizeof values/sizeof *values;i++) wr32(g_mem,table+4*i,values[i]);
    return table;
}
void o_0043f7f0(void);
RT_WRAP(0043f7f0,nick_currency)
{
    o_0043f7f0();
    if (rt_unwinding) return;
    unsigned n=(unsigned)options_enum(OPT_NICK_CURRENCY);
    static const double multipliers[]={1,0.5,2,4,8};
    if (n && n<sizeof multipliers/sizeof *multipliers)
        wrf64(g_mem,0xad9cb8u,rdf64(g_mem,0xad9cb8u)*multipliers[n]);
}

/* makeyourpotential200, Patcher.cs: human reset 0x5fb810 and match-day end
 * 0x6b5cd7. Like the original HUMAN_MANAGER, human slots are the last 16
 * staff records (holiday_next.c). Only non-player CA/PA is modified. */
void rt_nick_human_progress(void)
{
    if (!options_enum(OPT_NICK_HUMAN_POTENTIAL)) return;
    uint32_t base=rd32(g_mem,0xae23bcu), count=rd32(g_mem,0xae2364u);
    if (!base || count<16) return;
    for (unsigned i=0;i<16;i++) {
        uint32_t staff=base+(count-16+i)*110u;
        uint32_t nonplayer=rd32(g_mem,staff+0x69u);
        if (!nonplayer || nonplayer==UINT32_MAX) continue;
        wr16(g_mem,nonplayer+6u,200);
        unsigned target=(rd16(g_mem,nonplayer+8u)+rd16(g_mem,nonplayer+10u)+
                         rd16(g_mem,nonplayer+12u)+96u)>>7;
        unsigned ca=rd16(g_mem,nonplayer+4u);
        if (target>ca && ca<200) wr16(g_mem,nonplayer+4u,(uint16_t)(ca+1));
        else if (target<ca && ca>1) wr16(g_mem,nonplayer+4u,(uint16_t)(ca-1));
    }
}
void o_005fb810(void);
RT_WRAP(005fb810,nick_human_potential)
{
    uint32_t staff=rt_arg(0);
    o_005fb810();
    if (rt_unwinding) return;
    if (cpu.eax && options_enum(OPT_NICK_HUMAN_POTENTIAL) && staff) {
        uint32_t np=rd32(g_mem,staff+0x69u);
        if (np && np!=UINT32_MAX) wr16(g_mem,np+6u,200);
    }
}
