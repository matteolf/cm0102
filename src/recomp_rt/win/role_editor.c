/* Exact role/lane exclusions, saved inside the optional Gold season suffix.
 * Native position bytes are independent axes and cannot encode D(C)+M(R)
 * without also implying D(R). Never destroy those bytes to remove one pair. */
#include "win.h"
#include "role_editor.h"
#include <stdlib.h>
#define LIMIT 1000000u
#define ROW 28u
#define ALL ((UINT64_C(1)<<40)-1)
typedef struct {uint32_t id,names[3],birth;uint64_t removed;} Entry;
static Entry *entries;static uint32_t count;
static const uint8_t offsets[]={0xf,0x10,0x11,0x12,0x13,0x14,0x15,0x16};
static uint32_t get(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
static uint32_t checksum(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;for(uint32_t i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
static int valid(uint32_t s){return s>=0x10000u&&s<0xfff00000u&&rd32(g_mem,s)<rd32(g_mem,0xae2364u)&&rd32(g_mem,s+0x61)>=0x10000u&&rd32(g_mem,s+0x61)<0xfff00000u;}
static void identity(Entry *e,uint32_t s){e->id=rd32(g_mem,s);for(unsigned i=0;i<3;i++){uint32_t p=rd32(g_mem,s+4+i*4);e->names[i]=p?rd32(g_mem,p):UINT32_MAX;}e->birth=rd32(g_mem,s+0x10);}
static uint32_t index_of(uint32_t id){uint32_t lo=0,hi=count;while(lo<hi){uint32_t m=lo+(hi-lo)/2;if(entries[m].id<id)lo=m+1;else hi=m;}return lo;}
static Entry *find(uint32_t s){if(!count||!valid(s))return NULL;Entry key={0};identity(&key,s);uint32_t i=index_of(key.id);return i<count&&entries[i].id==key.id&&entries[i].birth==key.birth&&!memcmp(entries[i].names,key.names,sizeof key.names)?entries+i:NULL;}
int role_editor_raw_rating(uint32_t d,unsigned r,unsigned lane){if(r>=8||lane>=5)return 0;int pos=rd8(g_mem,d+offsets[r]);if(r==0)return lane==2?pos:0;int side=rd8(g_mem,d+(lane==0?0x18:lane==4?0x17:0x19));return pos<side?pos:side;}
int role_editor_allowed(uint32_t s,unsigned r,unsigned lane){if(r>=8||lane>=5)return 0;Entry *e=find(s);return !e||!(e->removed&(UINT64_C(1)<<(r*5+lane)));}
int role_editor_changed(uint32_t s){return find(s)!=NULL;}
int role_editor_accepts(uint32_t s,unsigned r,uint16_t mask)
{
 if(r>=8)return 0;static const uint16_t bits[]={0x80,0x100,0x200,0x400,0x800};
 for(unsigned l=0;l<5;l++)if((r||l==2)&&(!(mask&0xf80)||(mask&bits[l]))&&role_editor_allowed(s,r,l))return 1;
 return 0;
}
int role_editor_rating(uint32_t s,uint32_t d,unsigned r,uint16_t mask)
{return role_editor_accepts(s,r,mask)?rd8(g_mem,d+offsets[r]):0;}

int role_editor_remove(uint32_t s,unsigned r,unsigned lane)
{
 if(!valid(s)||r>8||lane>5||(r==8&&lane==5))return 0;
 Entry key={0},*old=find(s);identity(&key,s);key.removed=old?old->removed:0;
 for(unsigned a=0;a<8;a++)for(unsigned l=0;l<5;l++)if((r==8||r==a)&&(lane==5||lane==l))key.removed|=UINT64_C(1)<<(a*5+l);
 uint32_t d=rd32(g_mem,s+0x61);int remaining=0;
 for(unsigned a=0;a<8;a++)for(unsigned l=0;l<5;l++)if(!(key.removed&(UINT64_C(1)<<(a*5+l)))&&role_editor_raw_rating(d,a,l)>=10)remaining++;
 if(!remaining)return 0;
 uint32_t at=index_of(key.id);if(at<count&&entries[at].id==key.id){entries[at]=key;return 1;}
 if(count==LIMIT)return 0;Entry *next=realloc(entries,(size_t)(count+1)*sizeof *next);if(!next)return 0;entries=next;
 memmove(entries+at+1,entries+at,(count-at)*sizeof *entries);entries[at]=key;count++;return 1;
}
int role_editor_restore(uint32_t s){Entry *e=find(s);if(!e)return 0;uint32_t at=(uint32_t)(e-entries);memmove(e,e+1,(count-at-1)*sizeof *e);count--;return 1;}
void role_editor_reset(void){free(entries);entries=NULL;count=0;}
uint32_t role_editor_tail_size(void){return count?24+count*ROW:0;}
void role_editor_tail_write(uint8_t *out){if(!count)return;put(out,1);put(out+4,count);for(uint32_t i=0;i<count;i++){uint8_t *p=out+8+i*ROW;put(p,entries[i].id);for(unsigned j=0;j<3;j++)put(p+4+j*4,entries[i].names[j]);put(p+16,entries[i].birth);put(p+20,(uint32_t)entries[i].removed);put(p+24,(uint32_t)(entries[i].removed>>32));}uint32_t n=8+count*ROW;put(out+n,n);put(out+n+4,checksum(out,n));memcpy(out+n+8,"GOLDROLE",8);}
int role_editor_tail_split(const uint8_t *in,uint32_t n,uint32_t *base){*base=n;if(n<16||memcmp(in+n-8,"GOLDROLE",8))return 1;uint32_t bytes=get(in+n-16);if(bytes<8||bytes>n-16)return 0;uint32_t at=n-16-bytes;if(checksum(in+at,bytes)!=get(in+n-12))return 0;*base=at;return 1;}
int role_editor_tail_read(const uint8_t *in,uint32_t n,uint32_t base){if(base==n){role_editor_reset();return 1;}uint32_t at;if(!role_editor_tail_split(in,n,&at)||at!=base||base>n-24)return 0;const uint8_t *p=in+base;uint32_t nr=get(p+4);if(get(p)!=1||nr>LIMIT||n-base!=24+nr*ROW)return 0;Entry *next=nr?calloc(nr,sizeof *next):NULL;if(nr&&!next)return 0;for(uint32_t i=0;i<nr;i++){const uint8_t *q=p+8+i*ROW;next[i].id=get(q);for(unsigned j=0;j<3;j++)next[i].names[j]=get(q+4+j*4);next[i].birth=get(q+16);next[i].removed=(uint64_t)get(q+20)|(uint64_t)get(q+24)<<32;if(!next[i].removed||(next[i].removed&~ALL)||(i&&next[i].id<=next[i-1].id)){free(next);return 0;}}free(entries);entries=next;count=nr;return 1;}

/* Guest data pointer -> checked staff identity. No whole-database scan. */
uint32_t role_editor_staff_for_data(uint32_t d){uint32_t base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);for(uint32_t i=0;i<count;i++)if(entries[i].id<n){uint64_t s=(uint64_t)base+entries[i].id*110u;if(s<0xfff00000u&&valid((uint32_t)s)&&rd32(g_mem,(uint32_t)s+0x61)==d&&find((uint32_t)s))return (uint32_t)s;}return 0;}
