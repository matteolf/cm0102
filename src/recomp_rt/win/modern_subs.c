#include "win.h"
#include "options.h"
/* The fixture ABI has independent nibbles for named/used substitutes (+4d).
 * Keep the native 20-player team arrays: 11 starters plus nine substitutes. */
void starter_fixture_subs(uint32_t f)
{
 if(f<0x10000u || f>=0xfff00000u || !options_bool(OPT_STARTER_FIVE_SUBS))return;
 int year=rd16(g_mem,f+0x28),day=rd16(g_mem,f+0x2a);
 int now_year=rd16(g_mem,0xae2c92u),now_day=rd16(g_mem,0xae2c90u);
 if(year<now_year || (year==now_year && day<now_day))return;
 wr16(g_mem,f+0x4d,(rd16(g_mem,f+0x4d)&0xff00u)|0x59u);
}
void o_005ac920(void);
RT_WRAP(005ac920, modern_next_fixture)
{o_005ac920();if(!rt_unwinding)starter_fixture_subs(cpu.eax);}
void starter_fixture_list(uint32_t list)
{
 if(rt_unwinding || !list || !options_bool(OPT_STARTER_FIVE_SUBS))return;
 uint32_t row=rd32(g_mem,list+2);unsigned n=rd16(g_mem,list);
 for(unsigned i=0;row && i<n;i++,row=rd32(g_mem,row+6))starter_fixture_subs(rd32(g_mem,row));
}
