#include "../../src/recomp_rt/win/player_market.c"
#include <assert.h>
#include <stdio.h>
uint8_t *g_mem;Cpu cpu;Fpu fpu;int rt_unwinding;
const uint32_t rt_site_main_poll=0x12345678;
enum {SB=0x10000,PB=0x18000,CB=0x20000,SM=0x46000,CM=0x43000,CT=0x44000,STATES_AT=0x42000,TM=0x45000,PAIRS=0x50000,META=0x49000,STACK=0x80000};
static unsigned visited[90],bid_calls[90],evaluations,listings,loans,offers,refreshes;static int controlled=1,tier,game,creating;
static uint8_t interested[90];static uint64_t tick;
int tier_a_in_play(void){return tier;}
int season_game_on(void){return game;}
int season_change_is_creating(void){return creating;}
uint64_t host_unix_time_us(void){return tick+=100;}
void o_008423f0(void){}void o_00843e10(void){}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 cpu.eax=0xbad;fpu.top=6;
 if(fn==0x600c90){assert(n==3&&a[0]==CB);return controlled;}
 if(fn==0x8442b0){assert(n==1&&a[0]==SB+110);g_mem[CT+80+0x4e]|=2;loans++;return 0;}
 if(fn==0x842320){assert(n==2&&a[0]==SB+110&&a[1]==1);g_mem[CT+80+0x4e]|=1;listings++;return 0;}
 if(fn==0x5b7d20){assert(n==1&&a[0]==PB+70);return 0x210;}
 if(fn==0x849ce0){assert(n==4&&a[1]==SB+110&&a[2]==0&&a[3]==0);return interested[(a[0]-CB)/581u]?0x65000:0;}
 if(fn==0x842e10){assert(n==3&&a[0]==SB+110&&a[2]==0x210);unsigned i=(a[1]-CB)/581u;assert(i>0&&i<88);visited[i]++;evaluations++;if(i%7){interested[i]=1;return 1;}return 0;}
 if(fn==0x600a50){assert(n==5);unsigned i=(a[0]-CB)/581u;return i==5||(i==0&&controlled);}
 if(fn==0x83a730){assert(n==1);unsigned i=(a[0]-CB)/581u;assert(i!=5);g_mem[META+9*i+4]=1;g_mem[META+9*i+8]=0;refreshes++;return 0;}
 if(fn==0x84a020){assert(n==1&&cpu.ecx==SM);unsigned i=(a[0]-CB)/581u;assert(i>0&&i<88&&i!=5&&interested[i]);bid_calls[i]++;if(i==3)offers++;return 0;}
 if(fn==0x8c5cf0){assert(n==3&&cpu.ecx==TM&&a[0]==SB+110&&!a[1]&&!a[2]);return offers;}
 assert(!"unexpected original callback");return 0;
}
static uint32_t person_at(void){return SB+110;}
static void fixture(void)
{
 player_market_reset();memset(g_mem,0,0xf00000);memset(visited,0,sizeof visited);memset(interested,0,sizeof interested);memset(bid_calls,0,sizeof bid_calls);evaluations=listings=loans=offers=refreshes=0;controlled=1;tier=creating=0;game=1;rt_unwinding=0;
 wr32(g_mem,STAFF,SB);wr32(g_mem,STAFF_N,2);wr32(g_mem,0xae23c4,PB);wr32(g_mem,0xae236c,2);wr32(g_mem,CLUBS,CB);wr32(g_mem,CLUB_N,90);wr32(g_mem,0xae2350,1);
 wr32(g_mem,STATES,STATES_AT);wr32(g_mem,STATES_AT+79,1);wr32(g_mem,STATES_AT+83,UINT32_MAX);
 wr32(g_mem,CONTRACTS,CM);wr32(g_mem,CM,CT);wr32(g_mem,CM+4,2);wr32(g_mem,CM+8,2);wr32(g_mem,CT+80,1);wr32(g_mem,CT+84,0);
 wr32(g_mem,0xde1f54,TM);wr32(g_mem,TM+0x856,SM);wr32(g_mem,SM,PAIRS);wr32(g_mem,SM+8,100);wr32(g_mem,SM+0xdc,META);
 uint32_t p=person_at();wr32(g_mem,p,1);g_mem[p+0x5f]=2;wr32(g_mem,p+0x61,PB+70);wr32(g_mem,p+0x39,CB);wr32(g_mem,p+4,0x60000);strcpy(win_str(0x60000),"Test");wr32(g_mem,p+8,0x60040);strcpy(win_str(0x60040),"Player");wr16(g_mem,p+0x12,1870);wr16(g_mem,0xae2c92,1900);
 wr32(g_mem,0xae23d0,0x48000);wr32(g_mem,0xae2378,3);wr16(g_mem,0x48000+0x69,10);wr16(g_mem,0x48000+107+0x69,5);
 for(unsigned i=0;i<90;i++){uint32_t c=CB+i*581u;wr32(g_mem,c,i);wr16(g_mem,c+0x80,i?5000:9000);wr32(g_mem,c+0x53,i>=60?0x61000:0x62000);wr32(g_mem,c+0x57,0x48000+(i?107:0));wr32(g_mem,META+i*9u,0x65000);g_mem[META+i*9u+4]=1;}
 cpu=(Cpu){.esp=STACK,.eax=17,.ebx=29,.ecx=41};fpu=(Fpu){.top=3};
}
int main(void)
{
 g_mem=calloc(1,0xf00000);assert(g_mem);fixture();uint32_t p=person_at();Cpu before=cpu;Fpu fp=fpu;
 assert(player_market_can_offer(p));assert(!memcmp(&before,&cpu,sizeof cpu)&&!memcmp(&fp,&fpu,sizeof fpu));
 controlled=0;assert(!player_market_offer(p,0)&&!listings&&!proposal_count);controlled=1;
 wr32(g_mem,STATES_AT+83,0);assert(!player_market_can_offer(p));wr32(g_mem,STATES_AT+83,UINT32_MAX);
 wr16(g_mem,p+0x12,1900);assert(!player_market_can_offer(p));wr16(g_mem,p+0x12,1870);
 assert(player_market_offer(p,PLAYER_MARKET_TRANSFER)&&listings==1);assert(player_market_offer(p,0)&&proposal_count==1&&listings==1);
 player_market_poll(99);assert(!evaluations);player_market_poll(rt_site_main_poll);assert(evaluations>0&&evaluations<=16&&proposal_count==1);
 uint32_t cursor=proposals[0].cursor,n=player_market_tail_size(),base;uint8_t *saved=calloc(1,n+19);assert(saved);memset(saved,0xab,19);player_market_tail_write(saved+19);
 assert(player_market_tail_split(saved,n+19,&base)&&base==19);player_market_reset();assert(player_market_tail_read(saved,n+19,19)&&proposals[0].cursor==cursor);
 saved[20]^=1;assert(!player_market_tail_split(saved,n+19,&base)&&proposal_count==1);saved[20]^=1;
 for(unsigned i=0;i<100&&proposal_count;i++)player_market_poll(rt_site_main_poll);
 assert(!proposal_count);for(unsigned i=1;i<88;i++)assert(visited[i]==1);assert(!visited[88]&&!visited[89]);assert(visited[60]&&visited[87]);assert(bid_calls[3]&&offers&&!bid_calls[5]);
 /* Listed-for-loan targets get a wider final chance at lower-reputation clubs,
  * stronger for a lower domestic division. Refusals/terms remain native. */
 assert(player_market_offer(p,PLAYER_MARKET_LOAN)&&loans==1);
 assert(rt_market_loan_chance(p,CB+581,4,10));assert(!rt_market_loan_chance(p,CB+581,3,10));
 assert(!rt_market_loan_chance(p,CB+60*581,4,10));assert(rt_market_loan_chance(p,CB+60*581,6,10));
 wr16(g_mem,CB+581+0x80,9500);assert(!rt_market_loan_chance(p,CB+581,9,10));wr16(g_mem,CB+581+0x80,5000);
 g_mem[CT+80+0x4e]=1;assert(!rt_market_loan_chance(p,CB+581,9,10));g_mem[CT+80+0x4e]=3;
 wr32(g_mem,STATES_AT+83,0);assert(!rt_market_loan_chance(p,CB+581,9,10));wr32(g_mem,STATES_AT+83,UINT32_MAX);
 wr32(g_mem,CT+84,1);player_market_poll(rt_site_main_poll);assert(!proposal_count);wr32(g_mem,CT+84,0);
 /* More than fifteen interested clubs must not wrap the original nibble. */
 for(unsigned i=0;i<37;i++){wr32(g_mem,PAIRS+i*8,1);wr32(g_mem,PAIRS+i*8+4,i+1);}wr32(g_mem,SM+0x10,37);g_mem[STATES_AT+79+0xb]=0xa0;
 sync_interest(SM,p);assert(g_mem[STATES_AT+79+0xb]==0xaf);
 wr32(g_mem,SM+0x10,7);sync_interest(SM,p);assert(g_mem[STATES_AT+79+0xb]==0xa6);
 assert(!memcmp(&before,&cpu,sizeof cpu)&&!memcmp(&fp,&fpu,sizeof fpu));free(saved);player_market_reset();free(g_mem);
 g_mem=calloc(1,0xf00000);assert(g_mem);fixture();p=person_at();
 /* Standard UI listing in a pre-existing career: no Gold broadcast click. */
 g_mem[CT+80+0x4e]=1;g_mem[META+3*9+8]=101;g_mem[META+4*9+4]=2;
 game=0;player_market_poll(rt_site_main_poll);assert(!rd32(g_mem,COMPUTER_BIDS)&&!proposal_count);
 game=1;creating=1;player_market_poll(rt_site_main_poll);assert(!proposal_count);
 creating=0;tier=1;player_market_poll(rt_site_main_poll);assert(!rd32(g_mem,COMPUTER_BIDS)&&!proposal_count);
 tier=0;player_market_poll(rt_site_main_poll);assert(rd32(g_mem,COMPUTER_BIDS)==1&&proposal_count);
 for(unsigned i=0;i<100&&proposal_count;i++)player_market_poll(rt_site_main_poll);
 assert(!proposal_count&&offers==1&&bid_calls[3]==1&&refreshes==2&&bid_calls[4]&&!bid_calls[5]);
 for(unsigned i=0;i<20;i++)player_market_poll(rt_site_main_poll);
 assert(offers==1&&!proposal_count); /* no same-day spam */
 wr16(g_mem,0xae2c90,1);player_market_poll(rt_site_main_poll);assert(!proposal_count); /* open offer */
 offers=0;wr16(g_mem,0xae2c90,2);player_market_poll(rt_site_main_poll);assert(proposal_count);
 for(unsigned i=0;i<100&&proposal_count;i++)player_market_poll(rt_site_main_poll);
 assert(!proposal_count&&offers==1&&bid_calls[3]==2); /* existing interest converts to a new native offer */
 assert(rt_market_transfer_chance(p,CB+581,4,10)&&!rt_market_transfer_chance(p,CB+581,3,10));
 g_mem[CT+80+0x4e]=0;assert(!rt_market_transfer_chance(p,CB+581,9,10));
 offers=0;wr16(g_mem,0xae2c90,3);player_market_poll(rt_site_main_poll);assert(!proposal_count);
 fixture();controlled=0;g_mem[CT+80+0x4e]=1;player_market_poll(rt_site_main_poll);assert(!proposal_count&&!offers);
 player_market_reset();free(g_mem);
 puts("PASS automatic existing-save transfer listing, native bid path, retry, no human buyer, stale shortlist, original loan and save coverage");
}
