#include "intake_ledger.h"
#include <stdlib.h>
#include <string.h>

#define LIMIT 1000000u
#define ROW_BYTES 36u
#define BACKFILL_BATCHES 30u
typedef struct {uint8_t identity[32];uint32_t staff;} Entry;
static Entry *entries;
static uint32_t used,capacity;
static uint32_t backfill_cursor;
static int backfill_initialized,backfill_active;
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static uint32_t checksum(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
static int valid(const uint8_t *id){uint8_t any=0;if(!id)return 0;for(unsigned i=0;i<32;i++)any|=id[i];return any!=0;}
static uint32_t position(const uint8_t *id){uint32_t lo=0,hi=used;while(lo<hi){uint32_t m=lo+(hi-lo)/2;if(memcmp(entries[m].identity,id,32)<0)lo=m+1;else hi=m;}return lo;}
void intake_ledger_reset(void){free(entries);entries=NULL;used=capacity=backfill_cursor=0;backfill_initialized=backfill_active=0;}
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
 memcpy(entries[at].identity,id,32);entries[at].staff=staff;used++;return 1;
}
void intake_ledger_backfill_start(void)
{
 if(!backfill_initialized){backfill_initialized=1;backfill_active=1;backfill_cursor=0;}
}
int intake_ledger_backfill_take(uint32_t *batch)
{
 if(!batch || !backfill_active)return 0;
 *batch=backfill_cursor;
 return 1;
}
void intake_ledger_backfill_complete(void)
{
 if(!backfill_active)return;
 backfill_cursor++;
 if(backfill_cursor>=BACKFILL_BATCHES){backfill_cursor=BACKFILL_BATCHES;backfill_active=0;}
}
uint32_t intake_ledger_tail_size(void){return used||backfill_initialized?36u+used*ROW_BYTES:0;}
void intake_ledger_tail_write(uint8_t *out)
{
 if(!intake_ledger_tail_size())return;
 put32(out,2);put32(out+4,used);put32(out+8,(uint32_t)backfill_initialized);
 put32(out+12,(uint32_t)backfill_active);put32(out+16,backfill_cursor);
 for(uint32_t i=0;i<used;i++){memcpy(out+20+i*ROW_BYTES,entries[i].identity,32);put32(out+52+i*ROW_BYTES,entries[i].staff);}
 uint32_t n=20+used*ROW_BYTES;put32(out+n,n);put32(out+n+4,checksum(out,n));memcpy(out+n+8,"BOSINTAK",8);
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
 const uint8_t *p=in+base;uint32_t bytes=n-base-16,version=get32(p),k=get32(p+4),header;
 uint32_t initialized=0,active=0,cursor=0;
 if(version==1)header=8;
 else if(version==2){
  if(bytes<20u)return 0;
  header=20;initialized=get32(p+8);active=get32(p+12);cursor=get32(p+16);
  if(initialized>1||active>1||cursor>BACKFILL_BATCHES||(!initialized&&(active||cursor))||
     (active&&(!initialized||cursor>=BACKFILL_BATCHES))||
     (!active&&initialized&&cursor!=BACKFILL_BATCHES))return 0;
 }else return 0;
 if(k>LIMIT || bytes!=header+k*ROW_BYTES)return 0;
 Entry *next=k?malloc((size_t)k*sizeof *next):NULL;if(k && !next)return 0;
 for(uint32_t i=0;i<k;i++){
  const uint8_t *id=p+header+i*ROW_BYTES;uint32_t staff=get32(id+32);
  if(!valid(id) || staff==UINT32_MAX || (i && memcmp(next[i-1].identity,id,32)>=0)){free(next);return 0;}
  memcpy(next[i].identity,id,32);next[i].staff=staff;
 }
 free(entries);entries=next;used=capacity=k;backfill_initialized=(int)initialized;
 backfill_active=(int)active;backfill_cursor=cursor;return 1;
}
