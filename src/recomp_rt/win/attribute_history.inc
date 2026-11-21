/* Profile-only rolling history. Read displayed values; never apply/revert
 * training changes to a live player just to paint an indicator. */
#include <stdlib.h>
#define TREND_LIMIT 8192u
#define TREND_DAYS 30u
typedef struct {uint32_t day;uint8_t values[31];} TrendSample;
typedef struct {uint32_t id,birth,names[3],seen,n;uint8_t raw[70],cached[31];TrendSample samples[31];} TrendHistory;
static TrendHistory *history;
static uint32_t history_count,history_day,history_owners;
static uint32_t trend_hash(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;for(uint32_t i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
static uint32_t trend_get(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void trend_put(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static uint32_t trend_today(void)
{
 unsigned y=rd16(g_mem,0xae2c92u),d=rd16(g_mem,0xae2c90u);
 if(y<1901||y>9999||d>=365u+(y%4==0&&(y%100!=0||y%400==0)))return 0;
 unsigned previous=y-1;return previous*365u+previous/4u-previous/100u+previous/400u+d+1;
}
static int trend_identity(uint32_t staff,TrendHistory *key)
{
 uint32_t base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);
 if(!base||staff<base||(staff-base)%110u||(staff-base)/110u>=n)return 0;
 uint32_t player=rd32(g_mem,staff+0x61),players=rd32(g_mem,0xae23c4u),np=rd32(g_mem,0xae236cu);
 if(!players||player<players||(player-players)%70u||(player-players)/70u>=np||rd32(g_mem,player)>=np)return 0;
 key->id=rd32(g_mem,staff);key->birth=rd32(g_mem,staff+16);
 for(unsigned i=0;i<3;i++){uint32_t p=rd32(g_mem,staff+4+i*4);unsigned length=0;if(p){if(p<0x10000u||p>=0xfff00000u)return 0;while(length<51&&g_mem[p+length])length++;}key->names[i]=p?trend_hash(g_mem+p,length):0;}
 return key->id==(staff-base)/110u;
}
static int trend_same(const TrendHistory *a,const TrendHistory *b)
{return a->id==b->id&&a->birth==b->birth&&!memcmp(a->names,b->names,sizeof a->names);}
static int trend_capture(TrendHistory *h,uint32_t staff,uint32_t today)
{
 if(rt_unwinding)return 0;
 uint32_t p=rd32(g_mem,staff+0x61);uint8_t values[31];
 if(h->n&&h->cached[0]&&!memcmp(h->raw,g_mem+p,70))memcpy(values,h->cached,31);
 else{
  Cpu saved=cpu;Fpu fp=fpu;
  for(unsigned i=0;i<31;i++){
   uint32_t args[]={staff,i+1};uint32_t value=rt_callback(0x5431e0u,2,args)&255u;
   if(rt_unwinding){fpu=fp;return 0;}cpu=saved;fpu=fp;
   if(value<1||value>20)return 0;values[i]=(uint8_t)value;
  }
 }
 memcpy(h->raw,g_mem+p,70);memcpy(h->cached,values,31);
 if(h->n&&h->samples[h->n-1].day>today)h->n=0;
 /* Keep the oldest sample within the last thirty days. Old indicators expire
  * even when the player has stopped changing and the profile stays closed. */
 unsigned first=0;while(first<h->n&&h->samples[first].day+TREND_DAYS<today)first++;
 if(first){memmove(h->samples,h->samples+first,(h->n-first)*sizeof *h->samples);h->n-=first;}
 if(h->n&&h->samples[h->n-1].day==today)return 1; /* stable start-of-day baseline */
 if(h->n==31){memmove(h->samples,h->samples+1,30*sizeof *h->samples);h->n=30;}
 TrendSample *sample=h->samples+h->n++;sample->day=today;memcpy(sample->values,values,31);return 1;
}
void attribute_trends_reset(void){free(history);history=NULL;history_count=history_day=history_owners=0;}
static TrendHistory *trend_watch(uint32_t staff);
static unsigned trend_managed_clubs(uint32_t clubs[16])
{
 uint32_t base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u),cb=rd32(g_mem,0xae23b4u),nc=rd32(g_mem,0xae235cu);unsigned count=0;
 if(!base||n<16||!cb||nc>100000u)return 0;
 for(uint32_t i=n-16;i<n;i++){
  uint32_t club=rd32(g_mem,base+i*110u+0x39);
  if(club<cb||(club-cb)%581u||(club-cb)/581u>=nc)continue;
  unsigned j=0;while(j<count&&clubs[j]!=club)j++;if(j==count)clubs[count++]=club;
 }
 return count;
}
static int trend_owned(uint32_t staff,const uint32_t *clubs,unsigned n)
{uint32_t club=rd32(g_mem,staff+0x39);for(unsigned i=0;i<n;i++)if(clubs[i]==club)return 1;return 0;}
void attribute_trends_day(void)
{
 uint32_t today=trend_today(),clubs[16]={0};if(!today||rt_unwinding)return;
 unsigned owners=trend_managed_clubs(clubs);uint32_t signature=trend_hash((uint8_t*)clubs,owners*4u);
 if(today==history_day&&signature==history_owners)return;history_day=today;history_owners=signature;
 uint32_t base=rd32(g_mem,0xae23bcu),sn=rd32(g_mem,0xae2364u),out=0;
 for(uint32_t i=0;i<history_count;i++){
  TrendHistory key={0},*h=history+i;uint32_t staff=base+h->id*110u;
  if(h->id<sn&&trend_owned(staff,clubs,owners))h->seen=today;
  if(h->seen>today||h->seen+90u<today||!trend_identity(staff,&key)||!trend_same(h,&key))continue;
  if(!trend_capture(h,staff,today)){if(rt_unwinding){history_count=out;return;}continue;}
  if(out!=i)history[out]=*h;out++;
 }history_count=out;
 /* Seed every managed first/reserve/youth player, even if his profile was
  * never opened. Only one bounded scan per game day or ownership change. */
 if(!owners||!base||sn>2000000u)return;uint8_t *watched=calloc(sn?sn:1,1);if(!watched)return;
 for(uint32_t i=0;i<history_count;i++)if(history[i].id<sn)watched[history[i].id]=1;
 for(uint32_t i=0;i<sn&&!rt_unwinding;i++)if(!watched[i]){
  uint32_t staff=base+i*110u;if(g_mem[staff+0x5f]!=6&&trend_owned(staff,clubs,owners))trend_watch(staff);
 }
 free(watched);
}
static TrendHistory *trend_watch(uint32_t staff)
{
 uint32_t today=trend_today();TrendHistory key={0};if(!today||rt_unwinding||!trend_identity(staff,&key))return NULL;
 for(uint32_t i=0;i<history_count;i++)if(history[i].id==key.id){
  TrendHistory *h=history+i;if(!trend_same(h,&key))*h=key;h->seen=today;return trend_capture(h,staff,today)?h:NULL;
 }
 if(history_count==TREND_LIMIT)return NULL;
 TrendHistory *next=realloc(history,(size_t)(history_count+1)*sizeof *next);if(!next)return NULL;history=next;
 key.seen=today;history[history_count]=key;TrendHistory *h=history+history_count++;
 return trend_capture(h,staff,today)?h:NULL;
}
uint32_t attribute_trends_tail_size(void)
{uint32_t n=24;for(uint32_t i=0;i<history_count;i++)n+=28+35*history[i].n;return history_count?n:0;}
void attribute_trends_tail_write(uint8_t *out)
{
 if(!history_count)return;trend_put(out,1);trend_put(out+4,history_count);uint32_t at=8;
 for(uint32_t i=0;i<history_count;i++){
  TrendHistory *h=history+i;trend_put(out+at,h->id);trend_put(out+at+4,h->birth);
  for(unsigned j=0;j<3;j++)trend_put(out+at+8+4*j,h->names[j]);trend_put(out+at+20,h->seen);trend_put(out+at+24,h->n);at+=28;
  for(unsigned j=0;j<h->n;j++){trend_put(out+at,h->samples[j].day);memcpy(out+at+4,h->samples[j].values,31);at+=35;}
 }
 trend_put(out+at,at);trend_put(out+at+4,trend_hash(out,at));memcpy(out+at+8,"GOLDTRND",8);
}
int attribute_trends_tail_split(const uint8_t *in,uint32_t n,uint32_t *base)
{
 *base=n;if(n<16||memcmp(in+n-8,"GOLDTRND",8))return 1;
 uint32_t size=trend_get(in+n-16);if(size<8||size>n-16)return 0;
 uint32_t at=n-16-size;if(trend_hash(in+at,size)!=trend_get(in+n-12))return 0;*base=at;return 1;
}
int attribute_trends_tail_read(const uint8_t *in,uint32_t n,uint32_t base)
{
 if(base==n){attribute_trends_reset();return 1;}uint32_t found;
 if(!attribute_trends_tail_split(in,n,&found)||found!=base||n-base<24)return 0;
 const uint8_t *p=in+base;uint32_t count=trend_get(p+4),at=8,limit=n-base-16;
 if(trend_get(p)!=1||count>TREND_LIMIT)return 0;
 TrendHistory *next=calloc(count?count:1,sizeof *next);if(!next)return 0;
 for(uint32_t i=0;i<count;i++){
  if(at>limit||limit-at<28)goto bad;TrendHistory *h=next+i;h->id=trend_get(p+at);h->birth=trend_get(p+at+4);
  for(unsigned j=0;j<3;j++)h->names[j]=trend_get(p+at+8+4*j);h->seen=trend_get(p+at+20);h->n=trend_get(p+at+24);at+=28;
  if(h->id>=2000000u||h->n>31||h->n>(limit-at)/35u)goto bad;
  for(unsigned j=0;j<h->n;j++){
   h->samples[j].day=trend_get(p+at);memcpy(h->samples[j].values,p+at+4,31);at+=35;
   if(!h->samples[j].day||h->samples[j].day>h->seen+90u||(j&&h->samples[j-1].day>=h->samples[j].day))goto bad;
   for(unsigned k=0;k<31;k++)if(h->samples[j].values[k]<1||h->samples[j].values[k]>20)goto bad;
  }
  for(uint32_t j=0;j<i;j++)if(next[j].id==h->id)goto bad;
 }
 if(at!=limit)goto bad;free(history);history=next;history_count=count;history_day=history_owners=0;return 1;
bad:free(next);return 0;
}
