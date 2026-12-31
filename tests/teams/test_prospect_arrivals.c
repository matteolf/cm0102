#include "win.h"
#include "club_teams.h"
#include "options.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
enum {STAFF=0x20000,CLUBS=0x40000,TERMS=0x50000,MAIN=0x50100,LOAN=0x50200,OLD=0x50300,MANAGER=0x60000,DATA=0x70000,STACK=0x80000};
#define PERSON (STAFF+7*110u)
#define CLUB (CLUBS+3*581u)
static int creating,playable=1,categories=4,owner=1,succeeds=1,renewal,signed_now,loan_mode,native_team=1,clears;
void rt_fatal(const char *msg,...){fprintf(stderr,"%s\n",msg);abort();}
void f_004cf720(void);void f_004d01e0(void);
int season_change_is_creating(void){return creating;}
int youth_club_playable(unsigned c){assert(c==CLUB);return playable;}
int options_enum(OptionId id){assert(id==OPT_YOUTH_TEAMS);return categories;}
uint32_t rt_club_roster_data(uint32_t c,uint32_t free_slots){assert(c==CLUB&&!free_slots);return DATA;}
uint32_t rt_club_roster_capacity(uint32_t c){assert(c==CLUB);return 80;}
void youth_tactics_remove(uint32_t c,uint32_t p){assert(c==3&&p==7);clears++;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a){
 if(fn==0x4cf5a0||fn==0x4cf6d0){assert(n==1&&a[0]==PERSON&&cpu.ecx==MANAGER);return signed_now&&succeeds?(fn==0x4cf5a0?MAIN:LOAN):renewal?OLD:0;}
 if(fn==0x600c90){assert(n==3&&a[0]==CLUB);return owner;}
 if(fn==0x4cc130){assert(n==2&&a[0]==PERSON&&a[1]==CLUB);return 0x12340000u|(unsigned)native_team;}
 if(fn==0x4cbd20){assert(n==3&&a[0]==PERSON&&a[1]==CLUB);native_team=native_team==1?2:1;return 1;}
 if(fn==0x896fe0||fn==0x896c60)return 1;
 fprintf(stderr,"Unexpected callback %x\n",fn);abort();
}
static void sign(int loan){
 signed_now=1;
 if(succeeds){memcpy(g_mem+(loan?LOAN:MAIN),g_mem+TERMS,80);wr32(g_mem,PERSON+0x39,CLUB);}
 cpu.ebx=0xdeadbeef;rt_ret_stdcall(loan?0:(unsigned)succeeds,loan?1:2);
}
void o_004cf720(void){sign(0);}void o_004d01e0(void){sign(1);}
static void prepare(int age,unsigned status,int loan){
 club_teams_reset();creating=0;playable=owner=succeeds=1;categories=4;renewal=signed_now=clears=0;native_team=1;loan_mode=loan;
 memset(g_mem+TERMS,0,0x400);wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,0xae2364,100);wr32(g_mem,0xae23b4,CLUBS);wr32(g_mem,0xae235c,10);
 wr32(g_mem,PERSON,7);wr32(g_mem,PERSON+0x61,0x90000);wr32(g_mem,PERSON+0x39,0);wr16(g_mem,PERSON+0x18,(uint16_t)age);
 wr16(g_mem,PERSON+0x12,age>=0?(uint16_t)(2001-age):0);wr16(g_mem,PERSON+0x10,0);wr16(g_mem,0xae2c92,2001);wr16(g_mem,0xae2c90,100);
 wr32(g_mem,CLUB,3);wr32(g_mem,TERMS,7);wr32(g_mem,TERMS+4,3);g_mem[TERMS+0x4f]=(uint8_t)((status<<4)|0xb);g_mem[TERMS+0x35]=2;
 memset(g_mem+DATA,0,80*4);wr32(g_mem,DATA+75*4,PERSON);wr32(g_mem,0xde1d08,0xa0000);
}
static void run(void){
 cpu=(Cpu){.esp=STACK,.ecx=MANAGER,.edi=0x12345678};wr32(g_mem,STACK,0);wr32(g_mem,STACK+4,TERMS);wr32(g_mem,STACK+8,11);
 if(loan_mode)f_004d01e0();else f_004cf720();
 assert(cpu.esp==STACK+(loan_mode?8:12)&&cpu.ebx==0xdeadbeef&&cpu.edi==0x12345678);
 assert(cpu.eax==(loan_mode?0:(unsigned)succeeds));
}
static unsigned assigned(void){unsigned t;return club_team_assigned(3,7,&t)?t:UINT32_MAX;}
int main(void){
 g_mem=calloc(1,0x1000000);assert(g_mem);
 const int ages[]={12,13,14,15,16,17,18,19,20,21,30};
 const unsigned teams[]={CLUB_U14,CLUB_U14,CLUB_U16,CLUB_U16,CLUB_U18,CLUB_U18,CLUB_U20,CLUB_U20,CLUB_RESERVES,CLUB_RESERVES,CLUB_RESERVES};
 for(int loan=0;loan<2;loan++)for(unsigned status=5;status<=6;status++)for(unsigned i=0;i<sizeof ages/sizeof *ages;i++){
  prepare(ages[i],status,loan);run();assert(assigned()==teams[i]&&clears==1);assert(native_team==(teams[i]==CLUB_RESERVES?2:1));assert(g_mem[(loan?LOAN:MAIN)+0x4f]==(status<<4|0xb));
 }
 /* Renewing a prospect who was manually promoted must not demote him again. */
 for(int loan=0;loan<2;loan++){
  prepare(17,6,loan);renewal=1;wr32(g_mem,OLD,7);wr32(g_mem,OLD+4,3);assert(club_team_move(3,7,CLUB_FIRST,17));run();assert(assigned()==CLUB_FIRST&&!clears);
  prepare(17,5,loan);succeeds=0;run();assert(assigned()==UINT32_MAX&&!clears);
  prepare(17,5,loan);creating=1;run();assert(assigned()==UINT32_MAX&&!clears);
  prepare(17,5,loan);owner=0;run();assert(assigned()==UINT32_MAX&&!clears);
  prepare(13,5,loan);playable=0;run();assert(assigned()==CLUB_RESERVES&&native_team==2);
  prepare(13,6,loan);categories=0;run();assert(assigned()==CLUB_RESERVES);
  prepare(13,6,loan);categories=1;run();assert(assigned()==CLUB_U20);
  prepare(11,6,loan);run();assert(assigned()==UINT32_MAX&&!clears);
  prepare(13,6,loan);memset(g_mem+DATA,0,80*4);run();assert(assigned()==UINT32_MAX&&!clears);
 }
 for(unsigned status=0;status<16;status++)if(status!=5&&status!=6){prepare(17,status,0);run();assert(assigned()==UINT32_MAX&&!clears);}
 /* A child bought from an academy is kept in an Under team even on a
  * first-team contract, on AI clubs, or with Under options disabled. */
 for(int loan=0;loan<2;loan++){
  prepare(11,1,loan);g_mem[PERSON+0x5f]=2;
  uint32_t academy=CLUBS+581,nation=0x98000;
  wr32(g_mem,academy,1);wr32(g_mem,academy+0x53,nation);
  wr32(g_mem,0xae23a8,nation);wr32(g_mem,0xae2350,1);
  strcpy(win_str(nation+4),"Italy");strcpy(win_str(academy+4),"Ponte 2000");wr32(g_mem,PERSON+0x39,academy);
  owner=0;run();assert(assigned()==CLUB_U14);assert(club_team_has_academy_history(7));
  prepare(11,1,loan);wr32(g_mem,PERSON+0x39,academy);categories=0;owner=0;run();assert(assigned()==CLUB_U20);
 }
 /* Destination assignment uses the normal saved youth suffix. */
 prepare(15,5,0);run();uint32_t n=club_teams_tail_size(),base;uint8_t *tail=malloc(n);assert(tail);club_teams_tail_write(tail);club_teams_reset();assert(club_teams_tail_split(tail,n,&base)&&club_teams_tail_read(tail,n,base));assert(assigned()==CLUB_U16);free(tail);
 club_teams_reset();free(g_mem);puts("Prospect arrivals: both statuses, permanent/loan signings, age boundaries, renewals, failures, missing youth/roster, ownership and save suffix passed");
}
