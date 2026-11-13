/* Read-only phase snapshots. No game callbacks, RNG or guest writes. */
#include "win.h"
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
static uint8_t *previous;
static uint32_t previous_base,previous_count;
static unsigned sequence;
static int range(uint32_t p,uint64_t bytes)
{return p && (uint64_t)p+bytes<0xef000000u;}
static int tracked(uint32_t surname)
{
 if(!range(surname,64)||!memchr(g_mem+surname,0,64))return 0;
 const char *s=win_str(surname);
 return !strcasecmp(s,"Shevchenko")||!strcasecmp(s,"Samuel")||!strcasecmp(s,"Delvecchio")||!strcasecmp(s,"Del Vecchio")||!strcasecmp(s,"Tsigalko");
}
static void row(const char *kind,uint32_t id,const uint8_t *p)
{
 static const char hex[]="0123456789abcdef";char bytes[141];
 for(unsigned k=0;k<70;k++){bytes[k*2]=hex[p[k]>>4];bytes[k*2+1]=hex[p[k]&15];}bytes[140]=0;
 fprintf(stderr,"recomp: player audit %s id=%u CA=%d PA=%d bytes=%s\n",kind,id,(int16_t)rd16(p,5),(int16_t)rd16(p,7),bytes);
}
void rt_attribute_audit(const char *stage)
{
 uint32_t staff=rd32(g_mem,0xae23bcu),sn=rd32(g_mem,0xae2364u);
 uint32_t players=rd32(g_mem,0xae23c4u),pn=rd32(g_mem,0xae236cu);
 if(sn>2000000u||pn>1000000u||!range(staff,(uint64_t)sn*110)||!range(players,(uint64_t)pn*70))return;
 unsigned seq=++sequence;
 fprintf(stderr,"recomp: player audit #%u stage=%s date=%u/%d staff=%u players=%u bases=%08x/%08x build=state-audit-2\n",seq,stage,rd16(g_mem,0xae2c92u),(int16_t)rd16(g_mem,0xae2c90u)+1,sn,pn,staff,players);
 unsigned changed=0,abilities=0,skills=0,bad_ids=0,bad_links=0,shown=0;
 int compare=previous&&previous_base==players&&strcmp(stage,"after-load");
 for(uint32_t i=0;i<pn;i++){
  const uint8_t *p=g_mem+players+i*70u;
  if(rd32(p,0)!=i){if(bad_ids++<8)fprintf(stderr,"recomp: player audit INVALID row=%u stored_id=%u\n",i,rd32(p,0));}
  if(!compare||i>=previous_count||!memcmp(previous+i*70u,p,70))continue;
  const uint8_t *old=previous+i*70u;changed++;
  int ca=memcmp(old+5,p+5,4)!=0,attr=memcmp(old+15,p+15,54)!=0;
  abilities+=ca;skills+=attr;
  if((ca||attr)&&shown++<16){row("before",i,old);row("after",i,p);}
 }
 for(uint32_t i=0;i<sn;i++){
  uint32_t s=staff+i*110u,p=rd32(g_mem,s+0x61),last=rd32(g_mem,s+8);
  int valid=p>=players&&(p-players)%70u==0&&(p-players)/70u<pn;
  if(p&&!valid){if(bad_links++<8)fprintf(stderr,"recomp: player audit INVALID staff=%u player_link=%08x\n",i,p);}
  if(!tracked(last))continue;
  fprintf(stderr,"recomp: player audit TRACK stage=%s staff=%u surname=%.63s player_link=%08x valid=%d club=%08x type=%u\n",stage,i,win_str(last),p,valid,rd32(g_mem,s+0x39),g_mem[s+0x5f]);
  if(valid){uint32_t id=(p-players)/70u;
   if(compare&&id<previous_count&&memcmp(previous+id*70u,g_mem+p,70))row("tracked-before",id,previous+id*70u);
   row("tracked-now",id,g_mem+p);
  }
 }
 fprintf(stderr,"recomp: player audit #%u summary baseline=%d changed=%u CA_PA=%u skills=%u invalid_ids=%u invalid_links=%u detail_limit=16\n",seq,!compare,changed,abilities,skills,bad_ids,bad_links);
 uint8_t *next=realloc(previous,(size_t)pn*70u+1);
 if(!next){fprintf(stderr,"recomp: player audit snapshot unavailable: no host memory\n");free(previous);previous=NULL;previous_base=previous_count=0;return;}
 previous=next;memcpy(previous,g_mem+players,(size_t)pn*70u);previous_base=players;previous_count=pn;
}
