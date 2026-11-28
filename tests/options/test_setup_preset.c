#include "win.h"
#include "options.h"
#include "season_league_entries.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static int year=2001,remember=1,game_on,saves,prompts,confirmed,starts;
void start_date_screen_confirm(int y){assert(y==year);prompts++;}
int start_date_take_confirmation(void){int r=confirmed;confirmed=0;return r;}
static char saved[1100],database[50]="3.9.60";
int season_start_year(void){return year;}
int season_game_on(void){return game_on;}
int options_bool(OptionId id){assert(id==OPT_REMEMBER_SETUP);return remember;}
const char *options_string(OptionId id){return id==OPT_DATABASE?database:saved;}
int options_set(OptionId id,const char *value){assert(id==OPT_LAST_SETUP);snprintf(saved,sizeof saved,"%s",value);saves++;return 1;}
void o_00827d50(void){for(unsigned i=0;i<3;i++)g_mem[0x20000+i*290+0x11c]=i==0?2:0;g_mem[0x9b5981]=g_mem[0x9cc270]=1;}
void o_0081d010(void){}
void o_0081dc30(void){if(rd16(g_mem,0xdd6bdeu)==0xfffdu)starts++;}
void f_00827d50(void),f_0081d010(void),f_0081dc30(void);
static void enter(void){f_00827d50();f_0081d010();}
int main(void)
{
 setenv("RECOMP_SCRIPT","test",1);
 g_mem=calloc(1,SEASON_LEAGUE_STORAGE_END);assert(g_mem);cpu.esp=0x1000;wr32(g_mem,0x1004,(uint32_t)-1);wr16(g_mem,0xdd6bde,0xfffd);
 wr32(g_mem,0xae23a8,0x20000);
 for(unsigned i=0;i<3;i++){uint32_t p=0x20000+i*290;wr32(g_mem,p,i);snprintf((char *)g_mem+p+4,51,"Nation %u",i);wr32(g_mem,season_league_entry_address(i),p);}
 g_mem[0x2011c]=2;g_mem[0x20000+290+0x11c]=5;g_mem[0x9b5981]=0;g_mem[0x9cc270]=1;
 f_0081dc30();assert(saves==1 && saved[0]);char good[1100];strcpy(good,saved);
 enter();assert(g_mem[0x2011c]==2 && g_mem[0x20000+290+0x11c]==5 && !g_mem[0x9b5981]);
 assert(rd32(g_mem,0xae2d00)==3 && rd32(g_mem,0xae2d04)==1 && rd32(g_mem,0xae2d08)==0x20000);
 g_mem[0x20000+290+0x11c]=0;f_0081d010();assert(!g_mem[0x20000+290+0x11c]); /* rebuild must not reset user edits */
 year=2002;enter();assert(!g_mem[0x20000+290+0x11c]);year=2001;
 strcpy(database,"custom");enter();assert(!g_mem[0x20000+290+0x11c]);strcpy(database,"3.9.60");
 g_mem[0x20004]='X';enter();assert(!g_mem[0x20000+290+0x11c]);g_mem[0x20004]='N';
 saved[strlen(saved)-70]='f';enter();assert(!g_mem[0x20000+290+0x11c] && g_mem[0x9b5981]);strcpy(saved,good);
 remember=0;enter();assert(!g_mem[0x20000+290+0x11c]);f_0081dc30();assert(saves==1);
 remember=1;game_on=1;f_0081dc30();assert(saves==1);
 game_on=0;wr16(g_mem,0xdd6bde,0);wr32(g_mem,0x1004,7);wr32(g_mem,0xb74c4c,0x100000);
 wr16(g_mem,0x100000+7*0x18c+0xba966,0xfffd);f_0081dc30();assert(saves==2);
 wr16(g_mem,0x100000+7*0x18c+0xba966,0x39);f_0081dc30();assert(saves==2);
 /* Date confirmation happens on Start New Game, before this screen loads
  * country IDs. Select Leagues Next must save and continue without a modal. */
 unsetenv("RECOMP_SCRIPT");game_on=0;wr32(g_mem,0xae2d04u,1);cpu.esp=0x1000;wr32(g_mem,0x1004,UINT32_MAX);wr16(g_mem,0xdd6bdeu,0xfffd);
 int old_starts=starts;f_0081dc30();assert(prompts==0&&starts==old_starts+1);
 /* Additional rows round-trip on v3. The old layout rejects their preset. */
 uint32_t extra=season_league_entry_address(SEASON_LEAGUE_ENTRY_COUNT),nation=0x26000;
 wr32(g_mem,extra,nation);wr32(g_mem,extra+8,0x500000);wr32(g_mem,nation,42);
 strcpy((char *)g_mem+nation+4,"New Zealand");
 g_mem[nation+0x11c]=2;wr32(g_mem,0xae2d08,nation);
 f_0081dc30();assert(!strncmp(saved,"3:",2));
 g_mem[nation+0x11c]=0;enter();
 assert(g_mem[nation+0x11c]==2 && rd32(g_mem,0xae2d08)==nation);
 wr32(g_mem,extra+8,0);enter();
 assert(rd32(g_mem,0xae2d08)==nation && g_mem[0x9b5981]);
 strcpy(saved,good);enter();assert(rd32(g_mem,0xae2d08)==0x20000);
 free(g_mem);puts("PASS saved league setup: exact layout, season/database guards, counters, user edits, corrupt data and live-game isolation");
}

