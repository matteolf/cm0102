#include "win.h"
#include "options.h"
#include "start_date.h"
#include "season.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static int creating=1,game,year=2001,original_calls,date_calls,fail_date;
static char preference[40]="auto";
static RtFn build,input;
enum {STACK=0x10000,SCRATCH=0x100000,WIDGETS=0xb77c94+0xba95e};
const char *options_string(OptionId id){assert(id==OPT_START_DATE);return preference;}
int options_set(OptionId id,const char *s){assert(id==OPT_START_DATE);snprintf(preference,sizeof preference,"%s",s);return 1;}
int season_start_year(void){return year;}
int season_code_on(void){return 1;}
static int prepare_failure;
int season_screen_prepare_year(int y,char *error,size_t room){if(prepare_failure){snprintf(error,room,"No historical base");return 0;}return y>=1900&&y<=SEASON_NEW_GAME_LAST;}
int season_set_new_game(int y,int rules){assert(rules==-1);if(y<1900||y>SEASON_NEW_GAME_LAST)return 0;year=y;return 1;}
int season_game_on(void){return game;}
int season_last_start_year(void){return SEASON_NEW_GAME_LAST;}
int season_change_is_creating(void){return creating;}
uint32_t win_static_alloc(uint32_t size){assert(size==600+11*0xd4);return SCRATCH;}
uint32_t rt_host_fn(const char *name,RtFn fn)
{if(!strcmp(name,"start_date_build"))build=fn;else{assert(!strcmp(name,"start_date_input"));input=fn;}return 0x63000000;}
uint32_t rt_callback(uint32_t fn,int count,const uint32_t *a)
{
    if(fn==0x54a130){
        assert(cpu.ecx==0xdd6ec8&&count==4&&a[3]==UINT32_MAX);date_calls++;
        if(fail_date){rt_unwinding=1;cpu.eax=0xdead;return 0;}
        int day=(int)a[0]-1;for(unsigned m=1;m<=a[1];m++)day+=start_date_days(a[2],m);
        wr16(g_mem,0xdd6ec8,day);wr16(g_mem,0xdd6eca,a[2]);wr32(g_mem,0xdd6ecc,start_date_days(a[2],2)==29);
    }else if(fn==0x803fd0){assert(count==11&&strlen(win_str(a[9]))<=255);}
    else if(fn==0x5ed300){assert(count==11&&(a[7]==6||a[7]==3||a[7]==2));}
    else assert(fn==0x7fe600||fn==0x41c0d0||fn==0x803f30||fn==0x75db00||fn==0x803f80||fn==0x5edcc0||fn==0x7615d0||fn==0x7643d0);
    memset(&cpu,0xc3,sizeof cpu);return 1;
}
void o_00830520(void)
{
    original_calls++;wr16(g_mem,0xdd6ec8,209);wr16(g_mem,0xdd6eca,year);rt_ret_cdecl(1);
}
void f_00830520(void);
static void reset(void)
{cpu=(Cpu){.eax=17,.ebx=31,.ecx=23,.esp=STACK};wr32(g_mem,STACK,0x40000000);}
static void press(unsigned id)
{reset();wr32(g_mem,STACK+4,7);wr16(g_mem,WIDGETS+7*0x18c+8,id);input();assert(cpu.ebx==31&&cpu.esp==STACK+4);}
int main(void)
{
    g_mem=calloc(1,0xe00000);assert(g_mem);StartDate d;
    strcpy(preference,"2001-01-01");
    assert(rt_uefa_initial_year(2000)==2001&&rt_uefa_initial_year(2001)==2001);
    assert(rt_uefa_initial_year(2002)==2002);
    strcpy(preference,"2001-05-31");
    assert(rt_uefa_initial_year(2000)==2001);
    creating=0;assert(rt_uefa_initial_year(2000)==2000);creating=1;
    game=1;assert(rt_uefa_initial_year(2000)==2000);game=0;
    strcpy(preference,"2001-06-01");
    assert(rt_uefa_initial_year(2000)==2000);
    strcpy(preference,"auto");
    wr16(g_mem,0xdd6eca,2001);wr16(g_mem,0xdd6ec8,150);
    assert(rt_uefa_initial_year(2000)==2001); /* Automatic May 31. */
    wr16(g_mem,0xdd6ec8,151);
    assert(rt_uefa_initial_year(2000)==2000); /* Automatic June 1. */
    assert(!start_date_read(2001,&d));
    d=(StartDate){2001,5,1};assert(start_date_save(2001,&d));assert(!strcmp(preference,"2001-05-01"));
    assert(start_date_read(2001,&d)&&d.year==2001&&d.month==5&&d.day==1);
    assert(!start_date_read(2026,&d)&&start_date_preferred_year(0)==2001);
    strcpy(preference,"05-01");assert(start_date_read(2026,&d)&&d.year==2026);
    assert(start_date_preferred_year(1998)==1998); /* legacy MM-DD remains relative */
    assert(!start_date_valid(2001,&(StartDate){2000,5,1}));
    assert(!start_date_valid(2001,&(StartDate){2002,7,1}));
    assert(!start_date_valid(2001,&(StartDate){2002,6,30}));
    assert(!start_date_valid(2001,&(StartDate){2001,2,29}));
    assert(!start_date_save(2003,&(StartDate){2004,2,29}));
    assert(start_date_save(2004,&(StartDate){2004,2,29}));assert(start_date_read(2004,&d)&&d.year==2004);
    assert(!start_date_read(2005,&d)); /* same preference cannot invent 29 February 2005 */
    const char *bad[]={"2026-05-01","13-01","02-30","00-01","05-00","next:06-30","next:01-01","next:07-01","5-01","05-01junk"};
    for(unsigned i=0;i<sizeof bad/sizeof *bad;i++){strcpy(preference,bad[i]);assert(!start_date_read(2001,&d));}
    strcpy(preference,"05-01");reset();f_00830520();
    assert(original_calls==1&&date_calls==0&&rd16(g_mem,0xdd6ec8)==209);
    /* The original then subtracts four weeks. Custom date must replace THAT
     * result, not have four weeks subtracted from the user selection. */
    wr16(g_mem,0xdd6ec8,181);cpu.eax=SCRATCH+500;rt_start_date_apply(SCRATCH+500);
    assert(date_calls==1&&rd16(g_mem,0xdd6ec8)==120&&rd16(g_mem,0xdd6eca)==2001);
    assert(!memcmp(g_mem+SCRATCH+500,g_mem+0xdd6ec8,8));
    assert(cpu.eax==SCRATCH+500&&cpu.ecx==23&&cpu.ebx==31&&cpu.esp==STACK+4);
    assert(!rd16(g_mem,0xae2c90)); /* original simulation starts from January, no rewind */
    strcpy(preference,"auto");reset();f_00830520();rt_start_date_apply(SCRATCH+500);assert(date_calls==1&&rd16(g_mem,0xdd6ec8)==209);
    strcpy(preference,"05-01");creating=0;reset();rt_start_date_apply(SCRATCH+500);assert(date_calls==1);
    creating=1;game=1;reset();rt_start_date_apply(SCRATCH+500);assert(date_calls==1);game=0;
    fail_date=1;reset();rt_start_date_apply(SCRATCH+500);assert(rt_unwinding&&cpu.eax==0xdead);fail_date=0;rt_unwinding=0;
    /* Draft edits/cancel cannot change settings. Apply and automatic can. */
    start_date_screen_open(2001);assert(build&&input);reset();build();assert(cpu.ecx==23&&cpu.esp==STACK+4);
    press(0x7da1);assert(!strcmp(preference,"05-01"));press(0x7da8);assert(!strcmp(preference,"05-01"));
    start_date_screen_open(2001);press(0x7da1);press(0x7da6);assert(!strcmp(preference,"2001-05-02"));
    start_date_screen_open(2001);press(0x7da7);assert(!strcmp(preference,"auto:2001"));
    start_date_screen_confirm(2001);assert(!start_date_take_confirmation());press(0x7da8);assert(!start_date_take_confirmation());
    start_date_screen_confirm(2001);press(0x7da7);assert(start_date_take_confirmation()&&!start_date_take_confirmation());
    assert(start_date_valid(1900,&(StartDate){1900,2,28}));
    assert(!start_date_valid(1900,&(StartDate){1900,2,29}));
    assert(start_date_valid(2000,&(StartDate){2000,2,29}));
    start_date_screen_open(1900);press(0x7da4);press(0x7da7);
    assert(year==1900&&!strcmp(preference,"auto:1900")&&start_date_preferred_year(2001)==1900);
    strcpy(preference,"2026-01-01");
    start_date_screen_open(2026);press(0x7da5);press(0x7da6);
    assert(year==2027&&!strcmp(preference,"2027-01-01"));
    assert(start_date_preferred_year(2001)==2027);
    assert(start_date_save(2400,&(StartDate){2400,2,29}));
    assert(start_date_preferred_year(2001)==2400);
    start_date_screen_open(SEASON_NEW_GAME_LAST);press(0x7da5);press(0x7da7);
    assert(year==SEASON_NEW_GAME_LAST&&!strcmp(preference,"auto:2998"));
    start_date_screen_open(2000);press(0x7da5);press(0x7da8);
    assert(year==SEASON_NEW_GAME_LAST&&!strcmp(preference,"auto:2998")); /* cancelled year is a draft */
    prepare_failure=1;start_date_screen_open(1970);press(0x7da6);
    assert(year==SEASON_NEW_GAME_LAST&&!strcmp(preference,"auto:2998")); /* no future-base fallback or settings write */
    press(0x7da8);prepare_failure=0;
    strcpy(preference,"auto:1899");assert(start_date_preferred_year(2001)==2001);
    strcpy(preference,"auto:2999");assert(start_date_preferred_year(2001)==2001);
    strcpy(preference,"1900-02-29");assert(start_date_preferred_year(2001)==2001);
    free(g_mem);puts("Start date: May target, original delegation/ABI, leap dates, bounds, live-game guard, UI draft/apply/cancel and auto passed");
}
