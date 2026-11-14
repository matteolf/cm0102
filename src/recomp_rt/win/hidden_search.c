/* Small per-career, per-manager/list criteria. No bytes are added to native
 * SearchFilters (0x99 bytes) or player/staff objects. */
#include "win.h"
#include "options.h"
#include "hidden_search.h"
#include "ui_strings.h"
#define LIMIT 160u
#define ROW 34u
static struct Criteria {uint32_t owner;unsigned slot;uint16_t min[HIDDEN_SEARCH_COUNT];} records[LIMIT];
static unsigned count,epoch;
unsigned hidden_search_epoch(void){return epoch;}
unsigned hidden_search_limit(unsigned i){return i<11?20:200;}
const char *hidden_search_label(unsigned i)
{
 static const char *const labels[]={"Adaptability","Big Matches","Consistency","Corners","Dirtiness","Fitness","Injury Prone","Loyalty","One On Ones","Penalties","Versatility","Current Ability","Potential Ability"};
 if(i>=HIDDEN_SEARCH_COUNT)return "";
 return i==11?ui_text("Current Ability (CA)","Abilita' corrente (CA)"):i==12?ui_text("Potential Ability (PA)","Abilita' potenziale (PA)"):ui_attribute_label(labels[i]);
}
void hidden_search_reset(void){epoch++;count=0;memset(records,0,sizeof records);}
static unsigned find(uint32_t owner,unsigned slot){unsigned i=0;while(i<count&&(records[i].owner!=owner||records[i].slot!=slot))i++;return i;}
int rt_hidden_search_active(uint32_t search){return options_bool(OPT_HIDDEN_SEARCH) && count && find(rd32(g_mem,search),rd8(g_mem,search+4))<count;}
void hidden_search_get(uint32_t owner,unsigned slot,uint16_t out[HIDDEN_SEARCH_COUNT])
{unsigned i=find(owner,slot);for(unsigned j=0;j<HIDDEN_SEARCH_COUNT;j++)out[j]=i<count?records[i].min[j]:1;}
void hidden_search_set(uint32_t owner,unsigned slot,const uint16_t in[HIDDEN_SEARCH_COUNT])
{
 if(slot>=10)return;unsigned active=0;for(unsigned j=0;j<HIDDEN_SEARCH_COUNT;j++)if(in[j]<1||in[j]>hidden_search_limit(j))return;else active|=in[j]>1;
 unsigned i=find(owner,slot);if(!active){if(i<count)records[i]=records[--count];return;}
 if(i==count){if(count==LIMIT)return;count++;}records[i].owner=owner;records[i].slot=slot;memcpy(records[i].min,in,sizeof records[i].min);
}
int hidden_search_matches_for(uint32_t owner,unsigned slot,uint32_t staff,int non_player)
{
 unsigned at=find(owner,slot);if(at==count)return 1;
 uint32_t data=rd32(g_mem,staff+0x61);static const unsigned off[]={0x56,0x2c,0x21,0x22,0x25,0x34,0x2d,0x59,0x35,0x38,0x42,5,7};
 for(unsigned i=0;i<HIDDEN_SEARCH_COUNT;i++){
  unsigned min=records[at].min[i];if(min<=1)continue;
  uint32_t source=i==0||i==7?staff:data;unsigned offset=off[i];
  if(i>=11 && (non_player || !data)){source=rd32(g_mem,staff+0x69);offset=i==11?4:6;}
  if(!source)return 0;
  int value=i>=11?(int16_t)rd16(g_mem,source+offset):rd8(g_mem,source+offset);
  if(i==8||i==9){Cpu saved=cpu;uint32_t a[]={data,(uint32_t)(int32_t)(int8_t)value};value=(int)(uint8_t)rt_callback(i==8&&rd8(g_mem,data+0x0f)<14?0x5442f0u:0x544380u,2,a);if(rt_unwinding)return 0;cpu=saved;}
  if(value<(int)min)return 0;
 }
 return 1;
}
int hidden_search_matches(uint32_t owner,unsigned slot,uint32_t staff){return hidden_search_matches_for(owner,slot,staff,0);}
static uint32_t get(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static uint32_t checksum(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;for(uint32_t i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
uint32_t hidden_search_tail_size(void){return count?24+count*ROW:0;}
void hidden_search_tail_write(uint8_t *out)
{
 if(!count)return;put(out,1);put(out+4,count);
 for(unsigned i=0;i<count;i++){uint8_t *p=out+8+i*ROW;put(p,records[i].owner);put(p+4,records[i].slot);for(unsigned j=0;j<HIDDEN_SEARCH_COUNT;j++){p[8+j*2]=(uint8_t)records[i].min[j];p[9+j*2]=(uint8_t)(records[i].min[j]>>8);}}
 uint32_t n=8+count*ROW;put(out+n,n);put(out+n+4,checksum(out,n));memcpy(out+n+8,"GOLDHIDF",8);
}
int hidden_search_tail_split(const uint8_t *in,uint32_t n,uint32_t *base)
{*base=n;if(n<16||memcmp(in+n-8,"GOLDHIDF",8))return 1;uint32_t bytes=get(in+n-16);if(bytes<8||bytes>n-16)return 0;uint32_t at=n-16-bytes;if(checksum(in+at,bytes)!=get(in+n-12))return 0;*base=at;return 1;}
int hidden_search_tail_read(const uint8_t *in,uint32_t n,uint32_t base)
{
 if(base==n){hidden_search_reset();return 1;}uint32_t at;if(!hidden_search_tail_split(in,n,&at)||at!=base||base>n-24)return 0;
 const uint8_t *p=in+base;unsigned k=get(p+4);if(get(p)!=1||k>LIMIT||n-base!=24+k*ROW)return 0;
 struct Criteria next[LIMIT];memset(next,0,sizeof next);
 for(unsigned i=0;i<k;i++){const uint8_t *r=p+8+i*ROW;next[i].owner=get(r);next[i].slot=get(r+4);if(next[i].slot>=10)return 0;for(unsigned j=0;j<i;j++)if(next[j].owner==next[i].owner&&next[j].slot==next[i].slot)return 0;for(unsigned j=0;j<HIDDEN_SEARCH_COUNT;j++){unsigned v=r[8+j*2]|r[9+j*2]<<8;if(v<1||v>hidden_search_limit(j))return 0;next[i].min[j]=v;}}
 memcpy(records,next,sizeof records);count=k;epoch++;return 1;
}
