#include "../../src/recomp_rt/rt.h"
#include "options.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

Cpu cpu; Fpu fpu; uint8_t *g_mem; int rt_unwinding;
static double original_interest;
void o_00846920(void) { ST(0)=original_interest; cpu.esp+=28; }
void f_00846920(void);
static double currency_rate;
void o_0043f7f0(void) { wrf64(g_mem,0xad9cb8,currency_rate); }
void f_0043f7f0(void);
void o_005fb810(void) { }
uint32_t rt_alloc_zero(uint32_t size) { (void)size; return 0x7000; }
int prestige_interest_eligible(uint32_t staff,uint32_t club);
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main(void)
{
    char folder[]="/tmp/nicks-test-XXXXXX",path[128];
    CHECK(mkdtemp(folder)); snprintf(path,sizeof path,"%s/settings.txt",folder);
    FILE *file=fopen(path,"w"); CHECK(file);
    fputs("# preserve user settings\nstarter_five_substitutes = on\nyouth_teams = 3\nunknown_future = keep\n",file); fclose(file);
    options_load(path);
    CHECK(options_bool(OPT_STARTER_FIVE_SUBS)); CHECK(options_enum(OPT_YOUTH_TEAMS)==3);
    unsigned feature=0;
#define NICK_OPTION(symbol,key,label,choices) CHECK(options_enum(OPT_NICK_##symbol)==0); CHECK(rt_nick_option(feature++)==0);
#include "nicks_options.inc"
#undef NICK_OPTION
    CHECK(!rt_nick_option(999)); CHECK(!options_bool(OPT_PRESTIGE_INTEREST));
    CHECK(options_set(OPT_NICK_SPEED,"x8")==1); CHECK(rt_nick_speed()==1250);
    CHECK(options_set(OPT_NICK_SPEED,"off")==1); CHECK(rt_nick_speed()==10000);
    CHECK(options_set(OPT_NICK_PREGEN_MULTIPLIER,"1.50")==1);
    CHECK(options_set(OPT_NICK_PREGEN_MULTIPLIER,"1.90")==1);
    CHECK(options_set(OPT_NICK_PREGEN_MULTIPLIER,"bad")==0);
    options_load(path); CHECK(!strcmp(options_string(OPT_NICK_PREGEN_MULTIPLIER),"1.90"));
    char contents[32768];file=fopen(path,"r"); CHECK(file);size_t n=fread(contents,1,sizeof contents-1,file);fclose(file);contents[n]=0;
    CHECK(strstr(contents,"unknown_future = keep"));CHECK(strstr(contents,"youth_teams = 3"));
    g_mem=calloc(1,16*1024*1024);CHECK(g_mem);
    uint32_t staff=0x1000,home=0x2000,away=home+0x245,stack=0x4000,reasons=0x5000;
    wr32(g_mem,0xae23bc,staff);wr32(g_mem,0xae2364,1);
    wr32(g_mem,0xae23b4,home);wr32(g_mem,0xae235c,2);
    wr32(g_mem,staff+0x61,0x6000);wr32(g_mem,staff+0x39,home);
    wr16(g_mem,home+0x80,2000);wr16(g_mem,away+0x80,5000);
    CHECK(!prestige_interest_eligible(staff,away));CHECK(options_set(OPT_PRESTIGE_INTEREST,"on")==1);
    CHECK(prestige_interest_eligible(staff,away));CHECK(!prestige_interest_eligible(staff,home));
    CHECK(!prestige_interest_eligible(staff+1,away));CHECK(!prestige_interest_eligible(staff,away+1));
    wr16(g_mem,away+0x80,2000);CHECK(!prestige_interest_eligible(staff,away));
    wr16(g_mem,away+0x80,5000);
    cpu.esp=stack;wr32(g_mem,stack+4,staff);wr32(g_mem,stack+8,away);wr32(g_mem,stack+24,reasons);
    wr32(g_mem,reasons,255);original_interest=0;f_00846920();
    CHECK(ST(0)==3.5);CHECK(rd32(g_mem,reasons)==0);CHECK(cpu.esp==stack+28);
    CHECK(rd32(g_mem,staff+0x39)==home); /* interest cannot move a player */
    CHECK(options_set(OPT_PRESTIGE_INTEREST,"off")==1);cpu.esp=stack;original_interest=0.25;
    wr32(g_mem,reasons,123);f_00846920();CHECK(ST(0)==0.25);CHECK(rd32(g_mem,reasons)==123);
    uint32_t table=rt_nick_bid_table();
    CHECK(rd32(g_mem,table)==0);CHECK(rd32(g_mem,table+4)==100000);
    CHECK(rd32(g_mem,table+12*4)==175000000);CHECK(rt_nick_bid_table()==table);
    currency_rate=0.75;CHECK(options_set(OPT_NICK_CURRENCY,"x4")==1);
    f_0043f7f0();CHECK(rdf64(g_mem,0xad9cb8)==3.0);
    f_0043f7f0();CHECK(rdf64(g_mem,0xad9cb8)==3.0); /* no compounding */
    CHECK(options_set(OPT_NICK_CURRENCY,"off")==1);f_0043f7f0();CHECK(rdf64(g_mem,0xad9cb8)==0.75);
    wr32(g_mem,0xae2364,16);wr32(g_mem,staff+0x69,0x8000);
    wr16(g_mem,0x8004,199);wr16(g_mem,0x8006,120);
    wr16(g_mem,0x8008,10000);wr16(g_mem,0x800a,10000);wr16(g_mem,0x800c,10000);
    rt_nick_human_progress();CHECK(rd16(g_mem,0x8006)==120);
    CHECK(options_set(OPT_NICK_HUMAN_POTENTIAL,"on")==1);rt_nick_human_progress();
    CHECK(rd16(g_mem,0x8006)==200);CHECK(rd16(g_mem,0x8004)==200);
    rt_nick_human_progress();CHECK(rd16(g_mem,0x8004)==200);
    CHECK(options_set(OPT_NICK_HUMAN_POTENTIAL,"off")==1);rt_nick_human_progress();CHECK(rd16(g_mem,0x8006)==200);
    free(g_mem);unlink(path);rmdir(folder);puts("nicks options and Gold interest: ok");return 0;
}
