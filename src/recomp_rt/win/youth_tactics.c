#include "youth_tactics.h"
#include "club_teams.h"
#include <stdlib.h>
#include <string.h>
static YouthTactics *rows;
static uint32_t count,capacity;
uint32_t youth_record_id(const uint8_t *p,unsigned o){return (uint32_t)p[o]|(uint32_t)p[o+1]<<8|(uint32_t)p[o+2]<<16|(uint32_t)p[o+3]<<24;}
void youth_record_put(uint8_t *p,unsigned o,uint32_t v){for(unsigned i=0;i<4;i++)p[o+i]=(uint8_t)(v>>(8*i));}
static int compare_key(const void *a,const void *b){uint64_t x,y;memcpy(&x,a,8);memcpy(&y,b,8);return x<y?-1:x>y;}
static uint32_t hash(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
YouthTactics *youth_tactics_get(uint32_t c,unsigned t,int create)
{
 if(c==UINT32_MAX || t<CLUB_U20 || t>=CLUB_TEAMS)return NULL;
 for(uint32_t i=0;i<count;i++)if(rows[i].club==c && rows[i].team==t)return rows+i;
 if(!create)return NULL;
 if(count==capacity){uint32_t n=capacity?capacity*2:16;if(n<capacity || n>UINT32_MAX/sizeof *rows)return NULL;YouthTactics *p=realloc(rows,(size_t)n*sizeof *p);if(!p)return NULL;rows=p;capacity=n;}
 YouthTactics *r=rows+count++;memset(r,0,sizeof *r);r->club=c;r->team=t;memset(r->record,255,sizeof r->record);memset(r->undo,255,sizeof r->undo);return r;
}
void youth_tactics_reset(void){for(uint32_t i=0;i<count;i++)free(rows[i].tactic);free(rows);rows=NULL;count=capacity=0;}
static void remove_record(uint8_t *r,uint32_t player)
{for(unsigned o=2;o<=0x82;o+=4)if(youth_record_id(r,o)==player)youth_record_put(r,o,UINT32_MAX);}
void youth_tactics_remove(uint32_t c,uint32_t player)
{for(uint32_t i=0;i<count;i++)if(rows[i].club==c){remove_record(rows[i].record,player);remove_record(rows[i].undo,player);}}
int youth_tactics_block_set(YouthTactics *s,const uint8_t *block)
{
 if(!s)return 0;
 if(!s->tactic){s->tactic=malloc(YOUTH_TACTIC_SIZE);if(!s->tactic)return 0;}
 memcpy(s->tactic,block,YOUTH_TACTIC_SIZE);return 1;
}
uint32_t youth_tactics_tail_size(void)
{
 uint64_t n=24;for(uint32_t i=0;i<count;i++)n+=157u+(rows[i].tactic?YOUTH_TACTIC_SIZE:0);
 if(n>UINT32_MAX)abort();
 return count?(uint32_t)n:0;
}
void youth_tactics_tail_write(uint8_t *out)
{
 if(!count)return;
 uint32_t at=8;youth_record_put(out,0,1);youth_record_put(out,4,count);
 for(uint32_t i=0;i<count;i++){
  YouthTactics *r=rows+i;uint32_t bytes=r->tactic?YOUTH_TACTIC_SIZE:0;
  youth_record_put(out,at,r->club);youth_record_put(out,at+4,r->team);memcpy(out+at+8,r->record,YOUTH_SELECTION_SIZE);youth_record_put(out,at+153,bytes);
  if(bytes)memcpy(out+at+157,r->tactic,bytes);
  at+=157+bytes;
 }
 youth_record_put(out,at,at);youth_record_put(out,at+4,hash(out,at));memcpy(out+at+8,"BOSYTACT",8);
}
int youth_tactics_tail_split(const uint8_t *in,uint32_t n,uint32_t *base)
{
 *base=n;if(n<16 || memcmp(in+n-8,"BOSYTACT",8))return 1;
 uint32_t bytes=youth_record_id(in,n-16);if(bytes<8 || bytes>n-16)return 0;
 uint32_t at=n-16-bytes;if(hash(in+at,bytes)!=youth_record_id(in,n-12))return 0;*base=at;return 1;
}
int youth_tactics_tail_read(const uint8_t *in,uint32_t n,uint32_t base)
{
 if(n==base)return 1;
 if(base>n || n-base<24)return 0;
 const uint8_t *p=in+base;uint32_t end=n-base-16,k=youth_record_id(p,4),at=8;
 if(youth_record_id(p,0)!=1 || k>(end-8)/157)return 0;
 YouthTactics *next=k?calloc(k,sizeof *next):NULL;uint64_t *keys=k?malloc((size_t)k*sizeof *keys):NULL;
 if(k && (!next || !keys)){free(next);free(keys);return 0;}
 for(uint32_t i=0;i<k;i++){
  if(end-at<157)goto bad;
  uint32_t c=youth_record_id(p,at),t=youth_record_id(p,at+4),bytes=youth_record_id(p,at+153);
  if(c==UINT32_MAX || t<CLUB_U20 || t>=CLUB_TEAMS || (bytes && bytes!=YOUTH_TACTIC_SIZE) || bytes>end-at-157)goto bad;
  keys[i]=((uint64_t)c<<32)|t;
  next[i].club=c;next[i].team=t;memcpy(next[i].record,p+at+8,YOUTH_SELECTION_SIZE);
  for(unsigned j=0;j<20;j++){uint32_t id=youth_record_id(next[i].record,2+j*4);if(id==UINT32_MAX)continue;for(unsigned m=0;m<j;m++)if(youth_record_id(next[i].record,2+m*4)==id)goto bad;}
  for(unsigned j=0;j<11;j++)if((int8_t)next[i].record[0x86+j]<-1 || (int8_t)next[i].record[0x86+j]>19)goto bad;
  if(bytes){next[i].tactic=malloc(bytes);if(!next[i].tactic)goto bad;memcpy(next[i].tactic,p+at+157,bytes);}
  at+=157+bytes;
 }
 if(at!=end)goto bad;
 if(k>1)qsort(keys,k,sizeof *keys,compare_key);
 for(uint32_t i=1;i<k;i++)if(keys[i]==keys[i-1])goto bad;
 free(keys);
 youth_tactics_reset();rows=next;count=capacity=k;return 1;
 bad:for(uint32_t i=0;i<k;i++)free(next[i].tactic);free(next);free(keys);return 0;
}
