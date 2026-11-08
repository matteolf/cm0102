/* Read-only evidence for the reported 2001 players. This never calls a game
 * function, consumes randomness or writes guest memory. */
#include "win.h"
#include "options.h"
#include <stdio.h>
#include <strings.h>
void rt_attribute_audit(const char *stage)
{
 uint32_t base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);
 uint32_t players=rd32(g_mem,0xae23c4u),count=rd32(g_mem,0xae236cu);
 if(!base || !players || (uint64_t)base+(uint64_t)n*110>UINT32_MAX)return;
 for(uint32_t i=0;i<n;i++){
  uint32_t s=base+i*110,p=rd32(g_mem,s+0x61),last=rd32(g_mem,s+8);
  if(!p || !last || p<players || (p-players)%70 || (p-players)/70>=count)continue;
  const char *name=win_str(last);
  if(strcasecmp(name,"Samuel") && strcasecmp(name,"Delvecchio") && strcasecmp(name,"Del Vecchio") && strcasecmp(name,"Tsigalko"))continue;
  fprintf(stderr,"recomp: attributes audit: %s database=%s staff=%u name=%s CA=%d PA=%d encoded=",stage,options_string(OPT_DATABASE),i,name,(int16_t)rd16(g_mem,p+5),(int16_t)rd16(g_mem,p+7));
  for(unsigned off=0xf;off<=0x44;off++)fprintf(stderr,"%s%d",off==0xf?"":",",(int8_t)g_mem[p+off]);
  fputc('\n',stderr);
 }
}
