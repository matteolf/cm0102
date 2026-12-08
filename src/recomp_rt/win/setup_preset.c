/* Stable pre-game preferences only; no fixtures, guest pointers or RNG state. */
#include "win.h"
#include "playable_divisions.h"
#include "start_date.h"
#include "season.h"
#include "season_league_entries.h"
#include "options.h"
#include "seasons_zip.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Keep byte-for-byte v2 preferences for the original league layout. */
_Static_assert(SEASON_LEAGUE_ENTRY_COUNT == 35, "version saved league preferences before expanding the table");
static int restore_pending;
static int layout(char digest[65],uint32_t *nations, unsigned count)
{
 SeasonsSha sha;seasons_sha_init(&sha);
 const char *db=options_string(OPT_DATABASE);seasons_sha_update(&sha,db,strlen(db)+1);
 for(unsigned i=0;i<count;i++){
  uint32_t n=rd32(g_mem,season_league_entry_address(i));nations[i]=n;
  if(n){seasons_sha_update(&sha,g_mem+n,4);seasons_sha_update(&sha,g_mem+n+4,51);}
  else{unsigned char zero[55]={0};seasons_sha_update(&sha,zero,sizeof zero);}
 }
 seasons_sha_hex(&sha,digest);return rd32(g_mem,0xae23a8u)!=0;
}
static void save_setup(void)
{
 if(season_game_on() || !options_bool(OPT_REMEMBER_SETUP))return;
 unsigned count=rt_league_entry_count();
 char key[65],flags[2*SEASON_LEAGUE_ACTIVE_CAPACITY+1],value[104+2*SEASON_LEAGUE_ACTIVE_CAPACITY];
 uint32_t nations[SEASON_LEAGUE_ACTIVE_CAPACITY];
 if(!layout(key,nations,count))return;
 for(unsigned i=0;i<count;i++)snprintf(flags+2*i,3,"%02x",nations[i]?g_mem[nations[i]+0x11c]&7u:0);
 unsigned preferred=count;
 for(unsigned i=0;i<count;i++)if(nations[i] && (g_mem[nations[i]+0x11c]&2u)){
  if(preferred==count)preferred=i;
  if(nations[i]==rd32(g_mem,0xae2d08u)){preferred=i;break;}
 }
 if(preferred==count)return;
 snprintf(value,sizeof value,"%d:%d:%u:%u:%u:%s:%s",count==SEASON_LEAGUE_ENTRY_COUNT?2:3,season_start_year(),g_mem[0x9b5981u]!=0,g_mem[0x9cc270u]!=0,preferred,key,flags);
 (void)options_set(OPT_LAST_SETUP,value);
}
static int hex(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
static void restore_setup(void)
{
 if(!restore_pending || season_game_on())return;restore_pending=0;
 if(!options_bool(OPT_REMEMBER_SETUP))return;
 unsigned count=rt_league_entry_count();
 char key[65],saved[65];int version,year,real,mask,preferred,flag_offset=0;
 uint32_t nations[SEASON_LEAGUE_ACTIVE_CAPACITY];unsigned char values[SEASON_LEAGUE_ACTIVE_CAPACITY];unsigned selected=0,total=0;uint32_t first=0;
 const char *serialized=options_string(OPT_LAST_SETUP);
 if(sscanf(serialized,"%d:%d:%d:%d:%d:%64[0-9a-f]:%n",&version,&year,&real,&mask,&preferred,saved,&flag_offset)!=6 || !flag_offset ||
    preferred<0 || year!=season_start_year() || (real!=0&&real!=1) || (mask!=0&&mask!=1))return;
 const char *flags=serialized+flag_offset;
 size_t bytes=strlen(flags);
 unsigned saved_count=(unsigned)(bytes/2);
 if(bytes%2 || saved_count>count ||
    saved_count<SEASON_LEAGUE_ENTRY_COUNT ||
    version!=(saved_count==SEASON_LEAGUE_ENTRY_COUNT?2:3) || (unsigned)preferred>=saved_count ||
    !layout(key,nations,count))return;
 /* Earlier builds have the same ordered prefix of nations. */
 if(saved_count<count && !layout(key,nations,saved_count))return;
 if(strcmp(saved,key))return;
 for(unsigned i=0;i<count;i++){
  int a=i<saved_count?hex(flags[i*2]):0,b=i<saved_count?hex(flags[i*2+1]):0;if(a<0||b<0)return;
  unsigned f=(unsigned)(a*16+b);if(f>7 || (f&3u)==3u || f==4u || (!nations[i]&&f))return;values[i]=(unsigned char)f;
  if(f){total++;if(f&4u)total++;}
  if(f&2u){selected++;if(!first)first=nations[i];}
 }
 if(!selected || !(values[preferred]&2u))return;
 first=nations[preferred];
 for(unsigned i=0;i<count;i++)if(nations[i])g_mem[nations[i]+0x11c]=values[i];
 wr32(g_mem,0xae2d00u,total);wr32(g_mem,0xae2d04u,selected);wr32(g_mem,0xae2d08u,first);
 g_mem[0x9b5981u]=(uint8_t)real;g_mem[0x9cc270u]=(uint8_t)mask;
 fprintf(stderr,"recomp: setup: reused saved league selection (%u playable nations)\n",selected);
}
void o_00827d50(void),o_0081d010(void),o_0081dc30(void);
RT_WRAP(00827d50, setup_defaults)
{playable_divisions_reset();o_00827d50();if(!rt_unwinding)restore_pending=1;}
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
 /* Year/date confirmation now runs from Start New Game before the data load.
  * Select Leagues already belongs to the chosen database and year here. */
 if(id==0xfffdu)save_setup();
 o_0081dc30();
}

