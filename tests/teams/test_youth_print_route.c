#include "../../src/recomp_rt/win/print_pdf.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static unsigned current_team,native_prints,under_prints,fail_print;
unsigned youth_club_screen_team(uint32_t club){assert(club==0x20000);return current_team;}
void youth_under_calendar_print(uint32_t club,unsigned team)
{assert(club==0x20000&&team==current_team);under_prints++;if(fail_print){rt_unwinding=1;cpu.esp=0x888;}}
void o_007d4460(void){if(current_team>=CLUB_U20)assert(!(rt_arg(2)&8u));native_prints++;rt_ret_cdecl(7);}
static void run(unsigned team,unsigned flags)
{
 current_team=team;cpu=(Cpu){.esp=0x10000,.ebx=91};wr32(g_mem,cpu.esp,0x400000);wr32(g_mem,cpu.esp+4,0x20000);wr32(g_mem,cpu.esp+12,flags);f_007d4460();
 if(rt_unwinding)assert(cpu.esp==0x888);else assert(cpu.esp==0x10004&&cpu.ebx==91);
 assert(!kind[0]&&!name[0]);
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);strcpy(win_str(0x20004),"Club");
 for(unsigned t=CLUB_U20;t<CLUB_TEAMS;t++)run(t,0x01800008u);
 assert(under_prints==4&&!native_prints);
 run(CLUB_FIRST,8);run(CLUB_RESERVES,8);run(CLUB_U14,1);run(CLUB_U14,4);
 assert(native_prints==4&&under_prints==4);
 run(CLUB_U14,9);assert(native_prints==5&&under_prints==5);
 fail_print=1;run(CLUB_U18,8);assert(rt_unwinding&&under_prints==6);free(g_mem);
 puts("PASS original club print menu: Under fixtures isolated; first/reserves and shared club prints unchanged; unwind preserved");
}
