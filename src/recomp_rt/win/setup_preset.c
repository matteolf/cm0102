/* Stable pre-game preferences only; no fixtures, guest pointers or RNG state. */
#include "win.h"
#include "start_date.h"
#include "season.h"
#include "options.h"
#include "seasons_zip.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int restore_pending;
static int layout(char digest[65],uint32_t nations[35])
{
 SeasonsSha sha;seasons_sha_init(&sha);
 const char *db=options_string(OPT_DATABASE);seasons_sha_update(&sha,db,strlen(db)+1);
 for(unsigned i=0;i<35;i++){
  uint32_t n=rd32(g_mem,0xb63d60u+i*0x48u);nations[i]=n;
  if(n){seasons_sha_update(&sha,g_mem+n,4);seasons_sha_update(&sha,g_mem+n+4,51);}
  else{unsigned char zero[55]={0};seasons_sha_update(&sha,zero,sizeof zero);}
 }
 seasons_sha_hex(&sha,digest);return rd32(g_mem,0xae23a8u)!=0;
}
static void save_setup(void)
{
 if(season_game_on() || !options_bool(OPT_REMEMBER_SETUP))return;
 char key[65],flags[71],value[200];uint32_t nations[35];
 if(!layout(key,nations))return;
 for(unsigned i=0;i<35;i++)snprintf(flags+2*i,3,"%02x",nations[i]?g_mem[nations[i]+0x11c]&7u:0);
 unsigned preferred=35;
 for(unsigned i=0;i<35;i++)if(nations[i] && (g_mem[nations[i]+0x11c]&2u)){
  if(preferred==35)preferred=i;
  if(nations[i]==rd32(g_mem,0xae2d08u)){preferred=i;break;}
 }
 if(preferred==35)return;
 snprintf(value,sizeof value,"2:%d:%u:%u:%u:%s:%s",season_start_year(),g_mem[0x9b5981u]!=0,g_mem[0x9cc270u]!=0,preferred,key,flags);
 (void)options_set(OPT_LAST_SETUP,value);
}
static int hex(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
static void restore_setup(void)
{
 if(!restore_pending || season_game_on())return;restore_pending=0;
 if(!options_bool(OPT_REMEMBER_SETUP))return;
 char key[65],saved[65],flags[71],tail;int version,year,real,mask,preferred;
 uint32_t nations[35];unsigned char values[35];unsigned selected=0,total=0;uint32_t first=0;
 if(!layout(key,nations))return;
 if(sscanf(options_string(OPT_LAST_SETUP),"%d:%d:%d:%d:%d:%64[0-9a-f]:%70[0-9a-f]%c",&version,&year,&real,&mask,&preferred,saved,flags,&tail)!=7 ||
    version!=2 || preferred<0 || preferred>=35 || year!=season_start_year() || (real!=0&&real!=1) || (mask!=0&&mask!=1) || strcmp(saved,key) || strlen(flags)!=70)return;
 for(unsigned i=0;i<35;i++){
  int a=hex(flags[i*2]),b=hex(flags[i*2+1]);if(a<0||b<0)return;
  unsigned f=(unsigned)(a*16+b);if(f>7 || (f&3u)==3u || f==4u || (!nations[i]&&f))return;values[i]=(unsigned char)f;
  if(f){total++;if(f&4u)total++;}
  if(f&2u){selected++;if(!first)first=nations[i];}
 }
 if(!selected || !(values[preferred]&2u))return;
 first=nations[preferred];
 for(unsigned i=0;i<35;i++)if(nations[i])g_mem[nations[i]+0x11c]=values[i];
 wr32(g_mem,0xae2d00u,total);wr32(g_mem,0xae2d04u,selected);wr32(g_mem,0xae2d08u,first);
 g_mem[0x9b5981u]=(uint8_t)real;g_mem[0x9cc270u]=(uint8_t)mask;
 fprintf(stderr,"recomp: setup: reused saved league selection (%u playable nations)\n",selected);
}
void o_00827d50(void),o_0081d010(void),o_0081dc30(void);
RT_WRAP(00827d50, setup_defaults)
{o_00827d50();if(!rt_unwinding)restore_pending=1;}
RT_WRAP(0081d010, setup_restore)
{restore_setup();o_0081d010();}
RT_WRAP(0081dc30, setup_save)
{
 /* Next: persist before the original starts game creation (0x81e6a3). */
 int clicked=(int16_t)rt_arg(0),manager=(int16_t)rd16(g_mem,0xb77c7au);
 uint16_t id=0;
 /* Match the original's widget-ID lookup, including keyboard Next. The
  * callback argument is a widget index, not the action ID. */
 if(clicked>=0 && clicked<1200 && manager>=-1 && manager<16){
  uint32_t display=rd32(g_mem,(uint32_t)(0xb74c4cu+(int32_t)manager*0x300));
  if(display)id=rd16(g_mem,display+(uint32_t)clicked*0x18cu+0xba966u);
 }
 if(!id)id=rd16(g_mem,0xdd6bdeu);
 if(start_date_take_confirmation()){
  /* The picker has returned to Select Leagues. Resume the original keyboard
   * Next action here, never while the picker is still the active node. */
  uint32_t sp=cpu.esp,old_arg=rt_arg(0);uint16_t command=rd16(g_mem,0xdd6bdeu);
  wr32(g_mem,sp+4,UINT32_MAX);wr16(g_mem,0xdd6bdeu,0xfffd);save_setup();o_0081dc30();
  if(!rt_unwinding){wr32(g_mem,sp+4,old_arg);if(rd16(g_mem,0xdd6bdeu)==0xfffd)wr16(g_mem,0xdd6bdeu,command);}return;
 }
 if(!season_game_on()&&id==0xfffdu&&rd32(g_mem,0xae2d04u)&&!getenv("RECOMP_SCRIPT")){
  wr16(g_mem,0xdd6bdeu,0); /* consume keyboard Next before opening the modal */
  start_date_screen_confirm(season_start_year());if(!rt_unwinding)rt_ret_cdecl(0xfffffffcu);return;
 }
 if(id==0xfffdu)save_setup();
 o_0081dc30();
}

