/* Native listing/shortlisting, never synthetic bids or automatic acceptance.
 * Evidence and exact original addresses: docs/research/2026-11-23-player-market.md. */
#include "win.h"
#include "player_market.h"
#include "player_visibility.h"
#include "tier_a.h"
#include "season.h"
#include "season_change.h"
#include <stdlib.h>

#define STAFF 0xae23bcu
#define STAFF_N 0xae2364u
#define CLUBS 0xae23b4u
#define CLUB_N 0xae235cu
#define STATES 0xae2d0cu
#define CONTRACTS 0xae1050u
#include "../host.h"
#define SLICE_CLUBS 16u
#define QUEUE_LIMIT 2000000u
#define MARKET_CLUB_LIMIT 100000u
#define CONTRACT_SCAN_SLICE 4096u
#define COMPUTER_BIDS 0x9cd1f8u
static uint32_t scan_date,scan_cursor;
static uint32_t bid_date[MARKET_CLUB_LIMIT],refresh_date[MARKET_CLUB_LIMIT];
static uint8_t human_seller[MARKET_CLUB_LIMIT];
typedef struct { uint32_t id,employer,birth,names,kind,cursor,seen,interested; } Proposal;
static Proposal *proposals;static uint32_t proposal_count,proposal_next;

static int row(uint32_t p,uint32_t base,uint32_t count,unsigned size)
{return base&&p>=base&&(p-base)%size==0&&(p-base)/size<count;}
static uint32_t call(uint32_t fn,uint32_t self,int n,const uint32_t *a)
{
 Cpu saved=cpu;Fpu fp=fpu;cpu.ecx=self;uint32_t result=rt_callback(fn,n,a);
 if(!rt_unwinding){cpu=saved;fpu=fp;}return result;
}
static int club(uint32_t p)
{
 uint32_t n=rd32(g_mem,CLUB_N),nn=rd32(g_mem,0xae2350u);
 return nn<=n/2&&row(p,rd32(g_mem,CLUBS),n-2*nn,581)&&rd32(g_mem,p)==(p-rd32(g_mem,CLUBS))/581u;
}
static int person(uint32_t p)
{
 uint32_t base=rd32(g_mem,STAFF),n=rd32(g_mem,STAFF_N);
 if(!row(p,base,n,110)||rd32(g_mem,p)!=(p-base)/110u||g_mem[p+0x5f]!=2)return 0;
 uint32_t data=rd32(g_mem,p+0x61);
 return row(data,rd32(g_mem,0xae23c4u),rd32(g_mem,0xae236cu),70)&&player_is_visible(p);
}
static uint32_t contract(uint32_t p)
{
 if(!person(p))return 0;
 uint32_t states=rd32(g_mem,STATES),manager=rd32(g_mem,CONTRACTS);
 if(!states||!manager)return 0;
 uint32_t state=states+rd32(g_mem,p)*79u,index=rd32(g_mem,state);
 /* A second contract means the player is already on loan. */
 if(rd32(g_mem,state+4)!=UINT32_MAX)return 0;
 uint32_t table=rd32(g_mem,manager),used=rd32(g_mem,manager+8),capacity=rd32(g_mem,manager+4);
 if(!table||used>capacity||index>=used)return 0;
 uint32_t c=table+index*80u,id=rd32(g_mem,c+4);
 if(rd32(g_mem,c)!=rd32(g_mem,p)||id>=rd32(g_mem,CLUB_N)||(g_mem[c+0x35]&0x3f)==5)return 0;
 return club(rd32(g_mem,CLUBS)+id*581u)?c:0;
}
static uint32_t owner(uint32_t c){return rd32(g_mem,CLUBS)+rd32(g_mem,c+4)*581u;}
static uint32_t manager(void)
{uint32_t t=rd32(g_mem,0xde1f54u);return t?rd32(g_mem,t+0x856u):0;}
static int level(uint32_t c)
{
 uint32_t d=rd32(g_mem,c+0x57),base=rd32(g_mem,0xae23d0u),n=rd32(g_mem,0xae2378u);
 return row(d,base,n,107)?(int16_t)rd16(g_mem,d+0x69):-1;
}
static int smaller(uint32_t parent,uint32_t buyer)
{
 if(parent==buyer||!club(buyer))return 0;
 int a=(int16_t)rd16(g_mem,parent+0x80),b=(int16_t)rd16(g_mem,buyer+0x80);
 if(a<1||a>10000||b<1||b>10000)return 0;
 int from=level(parent),to=level(buyer);
 int lower=rd32(g_mem,parent+0x53)==rd32(g_mem,buyer+0x53)&&from>=0&&to>=0&&to<from;
 if(lower&&b<=a)return 3;
 return a>0&&b>0&&b+500<=a?2:0;
}
int player_market_can_offer(uint32_t p)
{
 if(rt_unwinding||tier_a_in_play()||!manager())return 0;
 uint32_t c=contract(p);if(!c)return 0;
 uint32_t args[]={owner(c),0,1};return call(0x600c90u,0,3,args)!=0&&!rt_unwinding;
}
static uint32_t name_hash(uint32_t person)
{
 uint32_t hash=2166136261u;
 for(unsigned off=4;off<=12;off+=4){uint32_t name=rd32(g_mem,person+off);if(name&&name!=UINT32_MAX)for(unsigned i=0;i<51&&g_mem[name+i];i++)hash=(hash^g_mem[name+i])*16777619u;hash=(hash^0xffu)*16777619u;}
 return hash;
}
void player_market_reset(void){
 free(proposals);proposals=NULL;proposal_count=proposal_next=scan_date=scan_cursor=0;
 memset(bid_date,0,sizeof bid_date);memset(refresh_date,0,sizeof refresh_date);memset(human_seller,0,sizeof human_seller);
}
static int queue_player(uint32_t p,uint32_t parent,unsigned kind)
{
 for(uint32_t i=0;i<proposal_count;i++)if(proposals[i].id==rd32(g_mem,p)&&proposals[i].kind==kind&&proposals[i].employer==rd32(g_mem,parent))return 1;
 if(proposal_count>=QUEUE_LIMIT)return 0;
 Proposal *next=realloc(proposals,(size_t)(proposal_count+1)*sizeof *next);if(!next)return 0;proposals=next;
 proposals[proposal_count++]=(Proposal){.id=rd32(g_mem,p),.employer=rd32(g_mem,parent),.birth=rd32(g_mem,p+0x10),.names=name_hash(p),.kind=kind};
 return 1;
}
int player_market_offer(uint32_t p,unsigned kind)
{
 if(kind>PLAYER_MARKET_LOAN||!player_market_can_offer(p))return 0;
 uint32_t c=contract(p),parent=owner(c),self=manager();
 for(uint32_t i=0;i<proposal_count;i++)if(proposals[i].id==rd32(g_mem,p)&&proposals[i].kind==kind&&proposals[i].employer==rd32(g_mem,parent))return 1;
 if(kind==PLAYER_MARKET_LOAN)call(0x8442b0u,0,1,&p);
 else if(!(g_mem[c+0x4e]&1u))call(0x842320u,self,2,(uint32_t[]){p,1});
 if(rt_unwinding)return 0;
 c=contract(p);if(!c||!(g_mem[c+0x4e]&(kind==PLAYER_MARKET_LOAN?2:1)))return 0;
 if(!queue_player(p,parent,kind))return 0;
 fprintf(stderr,"recomp: player offer queued to ALL clubs: staff=%u kind=%s\n",rd32(g_mem,p),kind==PLAYER_MARKET_LOAN?"loan":"transfer");return 1;
}
static void finished(uint32_t index)
{
 memmove(proposals+index,proposals+index+1,(size_t)(proposal_count-index-1)*sizeof *proposals);proposal_count--;
 if(!proposal_count){free(proposals);proposals=NULL;proposal_next=0;return;}if(proposal_next>=proposal_count)proposal_next=0;
}
/* Native offer count: exclude closed/refused/withdrawn offers. */
static uint32_t open_offers(uint32_t p)
{
 uint32_t tm=rd32(g_mem,0xde1f54u);
 return tm?call(0x8c5cf0u,tm,3,(uint32_t[]){p,0,0}):0;
}
/* Discover ordinary transfer-listed players in running saves, not just
 * players explicitly advertised through the Gold right-click menu.
 * Scan only validated main contracts; cache ownership per club and day. */
static void discover_listed(uint32_t base,uint32_t n,uint32_t cb,uint32_t cn,uint32_t date)
{
 if(scan_date!=date){scan_date=date;scan_cursor=0;memset(human_seller,0,sizeof human_seller);}
 uint32_t cm=rd32(g_mem,CONTRACTS);if(!cm||!base||!cb)return;
 uint32_t table=rd32(g_mem,cm),used=rd32(g_mem,cm+8),capacity=rd32(g_mem,cm+4);
 if(!table||used>capacity||used>QUEUE_LIMIT)return;
 uint64_t start=host_unix_time_us();
 for(unsigned i=0;scan_cursor<used&&i<CONTRACT_SCAN_SLICE;i++,scan_cursor++){
  uint32_t c=table+scan_cursor*80u;
  if(!(g_mem[c+0x4e]&1u))continue;
  uint32_t pid=rd32(g_mem,c),cid=rd32(g_mem,c+4);
  if(pid>=n||cid>=cn||cid>=MARKET_CLUB_LIMIT)continue;
  uint32_t p=base+pid*110u,parent=cb+cid*581u;
  if(!club(parent))continue;
  if(!human_seller[cid]){
   unsigned h=call(0x600a50u,0,5,(uint32_t[]){parent,0,1,0,0});
   if(rt_unwinding)return;
   human_seller[cid]=h?2:1;
  }
  if(human_seller[cid]==2&&contract(p)==c&&rd32(g_mem,p+0x39)==parent){
   int pending=0;for(uint32_t k=0;k<proposal_count;k++)if(proposals[k].id==pid&&proposals[k].employer==cid&&proposals[k].kind==PLAYER_MARKET_TRANSFER){pending=1;break;}
   if(!pending){
    uint32_t offers=open_offers(p);if(rt_unwinding)return;
    if(!offers&&queue_player(p,parent,PLAYER_MARKET_TRANSFER))
     fprintf(stderr,"recomp: automatic transfer-list invitation: staff=%u seller=%u\n",pid,cid);
   }
  }
  if(host_unix_time_us()-start>=1500){scan_cursor++;break;}
 }
}
/* The native suitability and bid loops both reject stale shortlist
 * assessments (age >=100); refresh the same way the daily club loop does,
 * at most once per club/day, and only for an initialized real AI club. */
static int prepare_buyer(uint32_t self,uint32_t buyer,uint32_t date)
{
 uint32_t id=rd32(g_mem,buyer),slots=rd32(g_mem,self+0xdcu);
 if(!club(buyer)||id>=MARKET_CLUB_LIMIT||!slots||!rd32(g_mem,buyer+0x53))return 0;
 uint32_t meta=slots+id*9u;
 if(!rd32(g_mem,meta)||(g_mem[meta+4]!=1&&g_mem[meta+4]!=2))return 0;
 if((g_mem[meta+4]==2||g_mem[meta+8]>=100)&&refresh_date[id]!=date){
  if(call(0x600a50u,0,5,(uint32_t[]){buyer,0,1,0,0})||rt_unwinding)return 0;
  refresh_date[id]=date;call(0x83a730u,self,1,&buyer);
  if(rt_unwinding)return 0;
  slots=rd32(g_mem,self+0xdcu);if(!slots)return 0;meta=slots+id*9u;
 }
 return rd32(g_mem,meta)&&g_mem[meta+4]==1&&g_mem[meta+8]<100;
}
static void try_native_bid(uint32_t self,uint32_t buyer,uint32_t date)
{
 uint32_t id=rd32(g_mem,buyer);
 if(id>=MARKET_CLUB_LIMIT||bid_date[id]==date)return;
 if(call(0x600a50u,0,5,(uint32_t[]){buyer,0,1,0,0})||rt_unwinding)return;
 bid_date[id]=date;
 /* This is the real native offer-building path, including budget, wages,
  * eligibility, existing negotiations, player willingness and inbox news. */
 call(0x84a020u,self,1,&buyer);
}
static void market_poll_inner(uint32_t ret)
{
 extern const uint32_t rt_site_main_poll;
 if(ret!=rt_site_main_poll||rt_unwinding||tier_a_in_play()||!season_game_on()||season_change_is_creating())return;
 uint32_t self=manager(),base=rd32(g_mem,STAFF),n=rd32(g_mem,STAFF_N),cb=rd32(g_mem,CLUBS),cn=rd32(g_mem,CLUB_N),nn=rd32(g_mem,0xae2350u);
 if(!self||!base||!cb||nn>cn/2||cn>MARKET_CLUB_LIMIT)return;
 uint32_t date=rd32(g_mem,0xae2c90u);if(!date)return;
 /* Gold normal careers must have a functioning computer market, also on
  * old saves. The explicit Tier A competitions-only test remains untouched. */
 if(!rd32(g_mem,COMPUTER_BIDS)){
  wr32(g_mem,COMPUTER_BIDS,1);
  fprintf(stderr,"recomp: computer transfer bidding enabled for normal career\n");
 }
 discover_listed(base,n,cb,cn,date);if(rt_unwinding||!proposal_count)return;
 if(proposal_next>=proposal_count)proposal_next=0;
 uint32_t index=proposal_next;Proposal *q=proposals+index;
 uint32_t person=q->id<n?base+q->id*110u:0,c=person?contract(person):0;
 if(!c||rd32(g_mem,owner(c))!=q->employer||rd32(g_mem,person+0x10)!=q->birth||name_hash(person)!=q->names||!(g_mem[c+0x4e]&(q->kind==PLAYER_MARKET_LOAN?2:1))){finished(index);return;}
 uint32_t parent=owner(c),mask=call(0x5b7d20u,0,1,(uint32_t[]){rd32(g_mem,person+0x61)});if(rt_unwinding)return;
 uint64_t start=host_unix_time_us();unsigned done=0;
 while(q->cursor<cn-2*nn&&done++<SLICE_CLUBS){
  uint32_t target=cb+q->cursor*581u;
  /* Every other real club is offered the player, regardless of nation,
   * league selection or reputation. The native evaluator decides interest. */
  if(target!=parent&&target!=rd32(g_mem,person+0x39)){
   int ready=prepare_buyer(self,target,date);if(rt_unwinding)return;
   if(ready){
    uint32_t entry=call(0x849ce0u,self,4,(uint32_t[]){target,person,0,0});if(rt_unwinding)return;
    if(!entry){uint32_t accepted=call(0x842e10u,self,3,(uint32_t[]){person,target,mask});if(rt_unwinding)return;q->interested+=!!accepted;entry=accepted;}
    if(entry){try_native_bid(self,target,date);if(rt_unwinding)return;}
   }
   q->seen++;
  }
  q->cursor++;
  if(!(q->cursor%256u))fprintf(stderr,"recomp: player market broadcast staff=%u progress=%u/%u interested=%u\n",q->id,q->cursor,cn-2*nn,q->interested);
  if(host_unix_time_us()-start>=1500)break;
 }
 if(q->cursor>=cn-2*nn){uint32_t offers=open_offers(person);if(rt_unwinding)return;fprintf(stderr,"recomp: player offered to ALL clubs: staff=%u kind=%s assessed=%u new_interested=%u open_offers=%u\n",q->id,q->kind==PLAYER_MARKET_LOAN?"loan":"transfer",q->seen,q->interested,offers);finished(index);}
 else proposal_next=(index+1)%proposal_count;
}
void player_market_poll(uint32_t ret)
{
 static int busy;if(busy)return;busy=1;market_poll_inner(ret);busy=0;
}
/* The original counter occupies four bits. Its pair arrays have no such
 * limit. Saturate that compatibility counter from the real saved AI pairs,
 * so a world-wide offer never wraps 15 -> 0, including after removals. */
static void sync_interest(uint32_t self,uint32_t p)
{
 if(rt_unwinding||!person(p))return;
 uint32_t table=rd32(g_mem,self),n=rd32(g_mem,self+0x10),capacity=rd32(g_mem,self+8),id=rd32(g_mem,p),count=0;
 if((!table&&n)||n>capacity||n>20000000u)return;
 uint32_t lo=0,hi=n;while(lo<hi){uint32_t mid=lo+(hi-lo)/2;if(rd32(g_mem,table+mid*8)<id)lo=mid+1;else hi=mid;}
 for(uint32_t i=lo;i<n&&rd32(g_mem,table+i*8)==id&&count<15;i++){
  uint32_t ci=rd32(g_mem,table+i*8+4);if(ci>=rd32(g_mem,CLUB_N))continue;
  uint32_t target=rd32(g_mem,CLUBS)+ci*581u;
  if(!call(0x600a50u,0,5,(uint32_t[]){target,0,1,0,0}))count++;
  if(rt_unwinding)return;
 }
 uint32_t state=rd32(g_mem,STATES);if(state){uint32_t at=state+id*79u+0xb;g_mem[at]=(uint8_t)((g_mem[at]&0xf0u)|count);}
}
void o_008423f0(void);void o_00843e10(void);
RT_WRAP(008423f0,market_interest_add)
{
 uint32_t self=cpu.ecx,p=rt_arg(0);o_008423f0();if(rt_unwinding)return;
 Cpu result=cpu;Fpu fp=fpu;sync_interest(self,p);if(!rt_unwinding){cpu=result;fpu=fp;}
}
RT_WRAP(00843e10,market_interest_remove)
{
 uint32_t self=cpu.ecx,p=rt_arg(0);o_00843e10();if(rt_unwinding)return;
 Cpu result=cpu;Fpu fp=fpu;sync_interest(self,p);if(!rt_unwinding){cpu=result;fpu=fp;}
}
int rt_market_loan_chance(uint32_t p,uint32_t buyer,uint32_t roll,uint32_t threshold)
{
 if(rt_unwinding||!threshold||roll>INT32_MAX||threshold>INT32_MAX||!club(buyer))return 0;
 uint32_t c=contract(p);if(!c||!(g_mem[c+0x4e]&2u))return 0;
 int boost=smaller(owner(c),buyer);if(!boost||(uint64_t)roll*(unsigned)boost<=threshold)return 0;
 static uint32_t day;static unsigned logged;
 uint32_t now=rd32(g_mem,0xae2c90u);if(day!=now){day=now;logged=0;}
 if(logged++<16)fprintf(stderr,"recomp: loan request opportunity: staff=%u borrower=%u factor=%d; native interest/rules still required\n",rd32(g_mem,p),rd32(g_mem,buyer),boost);
 return 1;
}

int rt_market_transfer_chance(uint32_t p,uint32_t buyer,uint32_t roll,uint32_t threshold)
{
 if(rt_unwinding||!club(buyer)||roll>INT32_MAX||threshold>INT32_MAX)return 0;
 uint32_t c=contract(p);if(!c||!(g_mem[c+0x4e]&1u)||owner(c)==buyer)return 0;
 return (uint64_t)roll*3u>threshold;
}

static uint32_t hash_bytes(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;for(uint32_t i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
static uint32_t get(const uint8_t *p){uint32_t v;memcpy(&v,p,4);return v;}
static void put(uint8_t *p,uint32_t n){memcpy(p,&n,4);}
uint32_t player_market_tail_size(void){return proposal_count?24+proposal_count*32u:0;}
void player_market_tail_write(uint8_t *out)
{
 if(!proposal_count)return;put(out,1);put(out+4,proposal_count);
 for(uint32_t i=0;i<proposal_count;i++){const Proposal *p=proposals+i;uint32_t fields[]={p->id,p->employer,p->birth,p->names,p->kind,p->cursor,p->seen,p->interested};for(unsigned j=0;j<8;j++)put(out+8+i*32u+j*4,fields[j]);}
 uint32_t n=8+proposal_count*32u;put(out+n,n);put(out+n+4,hash_bytes(out,n));memcpy(out+n+8,"GOLDMRKT",8);
}
int player_market_tail_split(const uint8_t *in,uint32_t n,uint32_t *base)
{
 *base=n;if(n<16||memcmp(in+n-8,"GOLDMRKT",8))return 1;
 uint32_t bytes=get(in+n-16);if(bytes<8||bytes>n-16)return 0;uint32_t at=n-16-bytes;
 if(hash_bytes(in+at,bytes)!=get(in+n-12))return 0;*base=at;return 1;
}
int player_market_tail_read(const uint8_t *in,uint32_t n,uint32_t base)
{
 if(base==n){player_market_reset();return 1;}uint32_t at;
 if(!player_market_tail_split(in,n,&at)||at!=base||base>n-24)return 0;
 const uint8_t *p=in+base;uint32_t count=get(p+4);
 if(get(p)!=1||count>QUEUE_LIMIT||n-base!=24+count*32u)return 0;
 Proposal *next=count?calloc(count,sizeof *next):NULL;if(count&&!next)return 0;
 for(uint32_t i=0;i<count;i++){
  const uint8_t *r=p+8+i*32u;next[i]=(Proposal){get(r),get(r+4),get(r+8),get(r+12),get(r+16),get(r+20),get(r+24),get(r+28)};
  if(next[i].kind>PLAYER_MARKET_LOAN||next[i].cursor>100000u||next[i].seen>next[i].cursor||next[i].interested>next[i].seen){free(next);return 0;}
 }
 player_market_reset();proposals=next;proposal_count=count;return 1;
}
