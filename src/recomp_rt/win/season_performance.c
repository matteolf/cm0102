/* Exact season hot paths; see docs/research/2026-11-15-june-performance.md. */
#include "win.h"
#include "season_league_entries.h"
#include "startup_log.h"
#include <stdlib.h>

static unsigned active;
void season_work_begin(void) { active++;win_season_io_begin(); }
void season_work_end(void)
{
    uint64_t hits,opens;win_season_io_end(&hits,&opens);
    if(active)active--;
    if(hits || opens)fprintf(stderr,"recomp: season history I/O: %llu descriptor reuses, %llu physical opens; files closed at pass end\n",
        (unsigned long long)hits,(unsigned long long)opens);
}
static uint64_t begin(const char *phase)
{
    if(!active)return 0;
    uint32_t entry=rt_arg(0);
    uint32_t offset = entry - SEASON_LEAGUE_ENTRY_BASE;
    int index = offset < SEASON_LEAGUE_ENTRY_COUNT * SEASON_LEAGUE_ENTRY_SIZE &&
        offset % SEASON_LEAGUE_ENTRY_SIZE == 0 ? (int)(offset / SEASON_LEAGUE_ENTRY_SIZE) : -1;
    fprintf(stderr,"recomp: season step BEGIN %s: entry=%d date=%u/%u\n",phase,index,
        rd16(g_mem,0xae2c90u),rd16(g_mem,0xae2c92u));fflush(stderr);return startup_clock();
}
static void end(const char *phase,uint64_t t)
{
    if(!active)return;
    uint64_t now=startup_clock();fprintf(stderr,"recomp: season step %s %s: %.3f seconds\n",
        rt_unwinding?"INTERRUPTED":"END",phase,now>=t?(double)(now-t)/1000000:0.0);fflush(stderr);
}
void o_00447880(void);void o_007c1350(void);void o_0059cdd0(void);void o_0086d6e0(void);
RT_WRAP(00447880,season_club_records)
{uint64_t t=begin("club records");o_00447880();end("club records",t);}
RT_WRAP(007c1350,season_player_history)
{uint64_t t=begin("player history");o_007c1350();end("player history",t);}
RT_WRAP(0059cdd0,season_finance_rollover)
{uint64_t t=begin("finance rollover");o_0059cdd0();end("finance rollover",t);}
RT_WRAP(0086d6e0,season_staff_records)
{uint64_t t=begin("staff records");o_0086d6e0();end("staff records",t);}
void o_0084b940(void);
RT_WRAP(0084b940,season_simulated_groups)
{uint64_t t=begin("simulated club groups");o_0084b940();end("simulated club groups",t);}
void o_0058e9b0(void);void o_0058f120(void);
RT_WRAP(0058e9b0,season_history_append_list)
{win_history_io_enter();o_0058e9b0();win_history_io_leave();}
RT_WRAP(0058f120,season_history_read_list)
{win_history_io_enter();o_0058f120();win_history_io_leave();}
void o_0058e340(void);
RT_WRAP(0058e340,season_history_append)
{win_history_io_enter();o_0058e340();win_history_io_leave();}

/* Exact interchange sort from 0x84bbb6..0x84bc48: preserve swaps and equal-key
 * ordering, so the following original shuffle consumes the same RNG stream.
 * Returns the last comparison's left club ID (needed for the live EBX).
 * No memory changes on fallback. */
uint32_t rt_season_sort_clubs(uint32_t table,uint32_t n)
{
    const char *mode=getenv("RECOMP_JUNE_FAST");
    uint32_t clubs=rd32(g_mem,0xae23b4u),count=rd32(g_mem,0xae235cu);
    if((mode && !strcmp(mode,"original")) || n<2 || n>count || !clubs)return UINT32_MAX;
    struct Item {uint32_t id;int16_t reputation;} *items=malloc((size_t)n*sizeof *items);
    if(!items)return UINT32_MAX;
    for(uint32_t i=0;i<n;i++) {
        uint32_t id=rd32(g_mem,table+4*i);
        if(id>=count){free(items);return UINT32_MAX;}
        items[i].id=id;items[i].reputation=(int16_t)rd16(g_mem,clubs+id*0x245u+0x80u);
    }
    uint32_t last=0;
    for(uint32_t i=0;i<n-1;i++)for(uint32_t j=i+1;j<n;j++) {
        last=items[i].id;
        if(items[i].reputation<items[j].reputation) {
            struct Item temporary=items[i];items[i]=items[j];items[j]=temporary;
        }
    }
    for(uint32_t i=0;i<n;i++)wr32(g_mem,table+4*i,items[i].id);
    free(items);return last;
}
