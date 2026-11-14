/* Provenance only: never changes native player records. Saved in a checked,
 * optional season suffix; old careers without provenance remain readable. */
#include "win.h"
#include "options.h"
#include "regen_origin.h"
#include "ui_strings.h"
#include <stdlib.h>
#define LIMIT 1000000u
#define ROW 152u
static struct Origin {uint32_t id,names[3],birth;char name[128];} *entries;
static uint32_t count,capacity;
static uint32_t get(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put(uint8_t *p,uint32_t x){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(x>>(8*i));}
static uint32_t checksum(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;for(uint32_t i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
static int valid(uint32_t s){return s>=0x10000 && s<0xfff00000u && rd32(g_mem,s)<rd32(g_mem,0xae2364u);}
void regen_origin_reset(void){free(entries);entries=NULL;count=capacity=0;}
static uint32_t name_id(uint32_t p){return p?rd32(g_mem,p):UINT32_MAX;}
static void identity(struct Origin *e,uint32_t s){e->id=rd32(g_mem,s);for(unsigned i=0;i<3;i++)e->names[i]=name_id(rd32(g_mem,s+4+i*4));e->birth=rd32(g_mem,s+0x10);}
void regen_origin_capture(uint32_t s,char name[128])
{
 name[0]=0;if(!valid(s))return;
 static uint32_t text;if(!text)text=win_static_alloc(128);
 Cpu saved=cpu;uint32_t a[]={s,text,128,1};rt_callback(0x53dba0u,4,a);
 if(!rt_unwinding){snprintf(name,128,"%s",win_str(text));cpu=saved;}
}
static struct Origin *entry(uint32_t id)
{
 uint32_t i=0;while(i<count && entries[i].id!=id)i++;
 if(i==count){if(count==LIMIT)rt_fatal("regen origin capacity");if(count==capacity){uint32_t cap=capacity?capacity*2:64;void *p=realloc(entries,(size_t)cap*sizeof *entries);if(!p)rt_fatal("regen origin allocation");entries=p;capacity=cap;}count++;}
 return entries+i;
}
void regen_origin_record(uint32_t s,const char *name)
{
 if(!valid(s)||!name||!*name)return;
 char copy[128];snprintf(copy,sizeof copy,"%s",name);
 struct Origin *e=entry(rd32(g_mem,s));identity(e,s);snprintf(e->name,128,"%s",copy);
}
void regen_origin_pool_record(uint32_t player,uint32_t staff)
{
 if(player>=0x80000000u)return;char name[128];regen_origin_capture(staff,name);if(!name[0])return;
 struct Origin *e=entry(player|0x80000000u);memset(e,0,sizeof *e);e->id=player|0x80000000u;snprintf(e->name,128,"%s",name);
}
const char *regen_origin_pool_name(uint32_t player)
{
 for(uint32_t i=0;i<count;i++)if(entries[i].id==(player|0x80000000u))return entries[i].name;
 return NULL;
}
const char *regen_origin_name(uint32_t s)
{
 if(!valid(s))return NULL;struct Origin current;identity(&current,s);
 for(uint32_t i=0;i<count;i++)if(entries[i].id==current.id && entries[i].birth==current.birth && !memcmp(entries[i].names,current.names,sizeof current.names))return entries[i].name;
 return NULL;
}
uint32_t regen_origin_tail_size(void){return count?24+count*ROW:0;}
void regen_origin_tail_write(uint8_t *out)
{
 if(!count)return;put(out,1);put(out+4,count);
 for(uint32_t i=0;i<count;i++){uint8_t *p=out+8+i*ROW;struct Origin *e=entries+i;put(p,e->id);for(unsigned j=0;j<3;j++)put(p+4+j*4,e->names[j]);put(p+16,e->birth);memcpy(p+20,e->name,128);put(p+148,0);}
 uint32_t n=8+count*ROW;put(out+n,n);put(out+n+4,checksum(out,n));memcpy(out+n+8,"GOLDREGE",8);
}
int regen_origin_tail_split(const uint8_t *in,uint32_t n,uint32_t *base)
{
 *base=n;if(n<16||memcmp(in+n-8,"GOLDREGE",8))return 1;
 uint32_t bytes=get(in+n-16);if(bytes<8||bytes>n-16)return 0;
 uint32_t at=n-16-bytes;if(checksum(in+at,bytes)!=get(in+n-12))return 0;
 *base=at;return 1;
}
int regen_origin_tail_read(const uint8_t *in,uint32_t n,uint32_t base)
{
 if(base==n){regen_origin_reset();return 1;}
 uint32_t at;if(!regen_origin_tail_split(in,n,&at)||at!=base||base>n-24)return 0;
 const uint8_t *p=in+base;uint32_t k=get(p+4);if(get(p)!=1||k>LIMIT||n-base!=24+k*ROW)return 0;
 struct Origin *next=calloc(k?k:1,sizeof *next);if(!next)return 0;
 for(uint32_t i=0;i<k;i++){const uint8_t *r=p+8+i*ROW;next[i].id=get(r);for(unsigned j=0;j<3;j++)next[i].names[j]=get(r+4+j*4);next[i].birth=get(r+16);memcpy(next[i].name,r+20,128);if(!memchr(next[i].name,0,128)){free(next);return 0;}}
 free(entries);entries=next;count=capacity=k;return 1;
}
