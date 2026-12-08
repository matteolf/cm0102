#define _POSIX_C_SOURCE 200809L
/* Exercise the real database-load and Start New Game wrappers. The original
 * reloads only when no nation is loaded (0x81ce00..0x81ce0d); manual catalogue imports
 * invalidate retained setup data without touching it during the import. */
#include "win.h"
#include "season.h"
#include "season_dates.h"
#include "seasons_db.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;
char win_game_dir[1024];
static uint32_t generation;
static int game_on, code_on=1, unwind_free;
static unsigned loads, starts, frees, prepared, prepared_start_screen, after_load;
enum { MEMORY=0xb00000, NATION=0x100000, STACK=0x200000 };

const uint32_t rt_site_start_screen_database_load=0x81ceaau;
const SeasonDateShifts season_date_shifts[1]={{0}};
const int season_date_shifts_count=0;
int season_code_on(void){return code_on;}
int season_start_year(void){return 2001;}
int start_date_absolute_year(void){return 0;}
int season_game_on(void){return game_on;}
const char *win_data_set_dir(void){return "";}
uint32_t historical_intake_generation(void){return generation;}
int historical_intake_prepare(const char *dir,int start_screen){assert(dir&&!*dir);prepared++;prepared_start_screen+=start_screen;return 1;}
void starting_players_restore(void){}
void historical_intake_after_load(void){after_load++;}
void season_records_before_load(const char *dir,int year){assert(dir&&!*dir&&year==2001);}
void season_records_after_load(void){}
void season_history_undo(void){}
void season_history_forget(void){}
void season_history_fill(const char *name,int year){assert(!name&&year==2001);}
int season_comps_records_stale(void){return 0;}
const SeasonKnownDb *seasons_db_identify(const char *dir){(void)dir;return NULL;}
void rt_fatal(const char *fmt,...){(void)fmt;abort();}

void f_00524d50(void);
void f_0081ce00(void);
void o_00524d50(void)
{
    loads++;
    wr32(g_mem,0xae23a8,NATION);
    cpu.eax=1;
}
void o_0081ce00(void)
{
    starts++;
    if(!rd32(g_mem,0xae23a8)){
        wr32(g_mem,cpu.esp,rt_site_start_screen_database_load);
        f_00524d50();
        wr32(g_mem,cpu.esp,0);
    }
    cpu.eax=42;
}
uint32_t rt_callback(uint32_t target,int n,const uint32_t *args)
{
    assert(target==0x528080&&n==0&&!args&&!game_on);
    frees++;
    wr32(g_mem,0xae23a8,0);
    if(unwind_free)rt_unwinding=1;
    return 0;
}

int main(int argc,char **argv)
{
    if(argc>1&&!strcmp(argv[1],"--season-code-off"))code_on=0;
    unsetenv("RECOMP_DATES_LOG");unsetenv("RECOMP_DATES_RESHIFT");
    g_mem=calloc(1,MEMORY);assert(g_mem);
    cpu.esp=STACK;
    f_00524d50();assert(loads==1&&prepared==1&&after_load==1);
    assert(!prepared_start_screen);
    f_0081ce00();assert(starts==1&&loads==1&&!frees&&cpu.eax==42);

    /* Import completion changes metadata only; existing setup pointers remain
     * valid until the next Start New Game frees and reloads their database. */
    generation++;
    assert(rd32(g_mem,0xae23a8)==NATION&&loads==1&&!frees);
    f_0081ce00();assert(starts==2&&loads==2&&frees==1&&cpu.eax==42);
    assert(prepared==2&&prepared_start_screen==1&&after_load==2);
    f_0081ce00();assert(starts==3&&loads==2&&frees==1);

    game_on=1;generation++;
    f_0081ce00();assert(starts==4&&loads==2&&frees==1);
    assert(rd32(g_mem,0xae23a8)==NATION);
    game_on=0;unwind_free=1;
    f_0081ce00();assert(starts==4&&loads==2&&frees==2&&rt_unwinding);
    assert(!rd32(g_mem,0xae23a8));
    rt_unwinding=0;unwind_free=0;
    f_0081ce00();assert(starts==5&&loads==3&&frees==2&&cpu.eax==42);
    assert(prepared==3&&prepared_start_screen==2&&after_load==3);
    season_dates_forget();free(g_mem);
    puts("PASS manual import invalidates retained setup database, live-world guard and unwind");
    return 0;
}
