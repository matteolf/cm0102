#include "intake_ledger.h"
#include <stdlib.h>
#include <string.h>

#define LIMIT 1000000u
#define ROW_BYTES 36u
typedef struct {uint8_t identity[32];uint32_t staff,player,club,nation,born,day,pending;} Entry;
static Entry *entries;
static uint32_t used,capacity;
static int sealed;
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static uint32_t checksum(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
static unsigned days_in_year(unsigned y){return 365u+(y%4u==0&&(y%100u!=0||y%400u==0));}
static int valid(const uint8_t *id){uint8_t any=0;if(!id)return 0;for(unsigned i=0;i<32;i++)any|=id[i];return any!=0;}
static uint32_t position(const uint8_t *id){uint32_t lo=0,hi=used;while(lo<hi){uint32_t m=lo+(hi-lo)/2;if(memcmp(entries[m].identity,id,32)<0)lo=m+1;else hi=m;}return lo;}
void intake_ledger_reset(void){free(entries);entries=NULL;used=capacity=0;sealed=0;}
uint32_t intake_ledger_count(void){return used;}
int intake_ledger_find(const uint8_t id[32],uint32_t *staff)
{
 if(!valid(id))return 0;
 uint32_t at=position(id);if(at==used || memcmp(entries[at].identity,id,32))return 0;
 if(staff)*staff=entries[at].staff;
 return 1;
}
int intake_ledger_reserve(uint32_t additional)
{
 if(additional>LIMIT-used)return 0;
 uint32_t need=used+additional;if(need<=capacity)return 1;
 uint32_t next=capacity?capacity:64;while(next<need){if(next>LIMIT/2){next=LIMIT;break;}next*=2;}
 Entry *p=realloc(entries,(size_t)next*sizeof *p);if(!p)return 0;
 entries=p;capacity=next;return 1;
}
int intake_ledger_record(const uint8_t id[32],uint32_t staff)
{
 if(!valid(id) || staff==UINT32_MAX)return 0;
 uint32_t at=position(id);
 if(at<used && !memcmp(entries[at].identity,id,32))return entries[at].staff==staff;
 if(!intake_ledger_reserve(1))return 0;
 memmove(entries+at+1,entries+at,(size_t)(used-at)*sizeof *entries);
 memset(entries+at,0,sizeof *entries);memcpy(entries[at].identity,id,32);entries[at].staff=staff;used++;return 1;
}
void intake_ledger_seal(void){sealed=1;}
int intake_ledger_sealed(void){return sealed;}
int intake_ledger_stage(const uint8_t id[32],uint32_t staff,uint32_t player,uint32_t club,uint32_t nation,unsigned born,unsigned day)
{
 if(player==UINT32_MAX||nation==UINT32_MAX||born<1901||born>9987||day>=days_in_year(born)||!intake_ledger_record(id,staff))return 0;
 Entry *e=entries+position(id);e->player=player;e->club=club;e->nation=nation;e->born=born;e->day=day;e->pending=1;return 1;
}
int intake_ledger_pending(uint32_t i,uint32_t *staff,uint32_t *player,uint32_t *club,uint32_t *nation,unsigned *born,unsigned *day)
{
 if(!sealed||i>=used||!entries[i].pending)return 0;
 Entry *e=entries+i;*staff=e->staff;*player=e->player;*club=e->club;*nation=e->nation;*born=e->born;*day=e->day;return 1;
}
void intake_ledger_activate(uint32_t i){if(i<used)entries[i].pending=0;}
uint32_t intake_ledger_tail_size(void){return sealed?28u+used*60u:used?24u+used*ROW_BYTES:0;}
void intake_ledger_tail_write(uint8_t *out)
{
 if(!used&&!sealed)return;
 unsigned stride=sealed?60u:ROW_BYTES,head=sealed?12u:8u;
 put32(out,sealed?2:1);put32(out+4,used);if(sealed)put32(out+8,1);
 for(uint32_t i=0;i<used;i++){
  uint8_t *p=out+head+i*stride;Entry *e=entries+i;memcpy(p,e->identity,32);put32(p+32,e->staff);
  if(sealed){put32(p+36,e->player);put32(p+40,e->club);put32(p+44,e->nation);put32(p+48,e->born);put32(p+52,e->day);put32(p+56,e->pending);}
 }
 uint32_t n=head+used*stride;put32(out+n,n);put32(out+n+4,checksum(out,n));memcpy(out+n+8,"BOSINTAK",8);
}
int intake_ledger_tail_split(const uint8_t *in,uint32_t n,uint32_t *base)
{
 *base=n;if(n<16 || memcmp(in+n-8,"BOSINTAK",8))return 1;
 uint32_t bytes=get32(in+n-16);if(bytes<8 || bytes>n-16)return 0;
 uint32_t at=n-16-bytes;if(checksum(in+at,bytes)!=get32(in+n-12))return 0;
 *base=at;return 1;
}
int intake_ledger_tail_read(const uint8_t *in,uint32_t n,uint32_t base)
{
 if(base==n){intake_ledger_reset();return 1;}
 uint32_t actual;
 if(base>n || !intake_ledger_tail_split(in,n,&actual) || actual!=base || n-base<24)return 0;
 const uint8_t *p=in+base;uint32_t bytes=n-base-16,k=get32(p+4),version=get32(p);
 if((version!=1&&version!=2)||k>LIMIT)return 0;
 uint32_t stride=version==2?60:ROW_BYTES,head=version==2?12:8;
 if(bytes!=head+k*stride||(version==2&&get32(p+8)!=1))return 0;
 Entry *next=k?calloc(k,sizeof *next):NULL;if(k && !next)return 0;
 for(uint32_t i=0;i<k;i++){
  const uint8_t *id=p+head+i*stride;Entry *e=next+i;uint32_t staff=get32(id+32);
  if(!valid(id) || staff==UINT32_MAX || (i && memcmp(next[i-1].identity,id,32)>=0)){free(next);return 0;}
  memcpy(e->identity,id,32);e->staff=staff;
  if(version==2){
   e->player=get32(id+36);e->club=get32(id+40);e->nation=get32(id+44);e->born=get32(id+48);e->day=get32(id+52);e->pending=get32(id+56);
   if(e->pending>1||(e->pending&&(e->player==UINT32_MAX||e->nation==UINT32_MAX||e->born<1901||e->born>9987||e->day>=days_in_year(e->born)))){free(next);return 0;}
  }
 }
 free(entries);entries=next;used=capacity=k;sealed=version==2;return 1;
}
