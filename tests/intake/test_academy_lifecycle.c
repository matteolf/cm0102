#define main legacy_intake_main
#define rt_callback original_callback
#include "test_runtime.c"
#undef rt_callback
#undef main
#include "club_organization.h"
#include "player_visibility.h"
static uint32_t random_state=17;static unsigned release_calls;
uint32_t rt_callback(uint32_t f,int n,const uint32_t *a)
{
 if(f==0x90cfc0){random_state=random_state*1664525u+1013904223u;return (random_state>>8)%a[0];}
 if(f==0x8c1870)return 0;
 if(f==0x8c16b0){release_calls++;return 1;}
 return original_callback(f,n,a);
}
int main(void)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();strcpy((char*)g_mem+CLUB+4,"Ponte 2000");strcpy((char*)g_mem+CLUB+56,"Ponte 2000");
 for(unsigned i=2;i<7;i++){uint32_t s=STAFF_BASE+i*110;wr32(g_mem,s+4,0x1700000+(i%5)*60);wr32(g_mem,s+8,0x1701000+((i+1)%5)*60);wr32(g_mem,s+0x1a,NATION);g_mem[s+0x5f]=1;}
 academy_regional=0;assert(academy_category(2026,2006)==CLUB_JUNIORES&&academy_juniores_overage_limit()==4);
 academy_regional=1;assert(academy_category(2026,2007)==CLUB_TEAMS&&academy_category(2026,2008)==CLUB_JUNIORES&&academy_juniores_overage_limit()==0);
 academy_regional=2;assert(academy_category(2026,2006)==CLUB_TEAMS&&academy_category(2026,2007)==CLUB_JUNIORES&&academy_juniores_overage_limit()==3);academy_regional=0;
 assert(club_youth_only(CLUB));date(2026,165);academy_new_game();academy_day();assert(!regen_calls);
 date(2026,166);academy_day();assert(regen_calls==8);unsigned pa_seen[201]={0},distinct=0;
 for(uint32_t i=0;i<40;i++){uint32_t s=STAFF_BASE+i*110;if(rd16(g_mem,s+18)!=2021)continue;assert(rd16(g_mem,s+24)==5&&player_is_visible(s));unsigned t;assert(club_team_assigned(0,i,&t)&&t==CLUB_ACADEMY_U6);unsigned pa=rd16(g_mem,rd32(g_mem,s+0x61)+7);assert(pa>=1&&pa<=200);if(!pa_seen[pa]++)distinct++;}
 assert(distinct>1);uint32_t size=academy_tail_size();assert(size==40);uint8_t *saved=malloc(size),*ledger=malloc(intake_ledger_tail_size());uint32_t ledger_size=intake_ledger_tail_size(),base;
 academy_tail_write(saved);intake_ledger_tail_write(ledger);academy_reset();assert(academy_tail_split(saved,size,&base)&&base==0&&academy_tail_read(saved,size,base));
 academy_day();assert(regen_calls==8);academy_day();assert(regen_calls==8);saved[10]^=1;assert(!academy_tail_split(saved,size,&base));saved[10]^=1;
 /* The same June renewal is denied in May, admitted on June 1, and is annual. */
 uint32_t s=STAFF_BASE+rd32(g_mem,0x1800000)*110,terms=0x1870000;memcpy(g_mem+terms,g_mem+0x1800000,80);
 wr16(g_mem,0x1800000+0x2d,180);wr16(g_mem,0x1800000+0x2f,2027);
 date(2027,150);assert(!academy_contract_offer(terms));date(2027,151);assert(academy_contract_offer(terms));assert(rd16(g_mem,terms+0x27)==2027&&rd16(g_mem,terms+0x25)==181&&rd16(g_mem,terms+0x2f)==2028&&rd16(g_mem,terms+0x2d)==181);
 /* Professional first/reserve clubs retain normal dates. */
 strcpy((char*)g_mem+CLUB+4,"AC Milan");uint8_t before[80];memcpy(before,g_mem+terms,80);date(2027,10);assert(academy_contract_offer(terms)&&!memcmp(before,g_mem+terms,80));
 strcpy((char*)g_mem+CLUB+4,"Ponte 2000");wr16(g_mem,s+18,2005);wr16(g_mem,s+24,22);wr32(g_mem,0xde1f54,0x1880000);date(2027,181);academy_day();assert(release_calls==1);
 free(saved);free(ledger);academy_reset();historical_intake_reset();intake_ledger_reset();club_teams_reset();free(g_mem);puts("PASS June16 career intake, random names/PA, save/reload, annual contracts, June renewal gate and overage release");return 0;
}
