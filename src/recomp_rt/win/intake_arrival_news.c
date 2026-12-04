#include "club_teams.h"
/* A normal, serialized native inbox item, delivered only to the receiving
 * club's human manager. See docs/research/2026-11-20-intake-identities.md. */
#include "win.h"
#include "intake_arrival_news.h"
#include "ui_strings.h"
#define ARRIVAL_TYPE 0x16f0u
#define ARRIVAL_MAGIC 0x494e544bu
static uint32_t item_buffer,text_buffer,name_buffer;
static uint32_t native(uint32_t fn,uint32_t self,unsigned n,const uint32_t *args)
{Cpu saved=cpu;cpu.ecx=self;uint32_t value=rt_callback(fn,n,args);if(!rt_unwinding)cpu=saved;return value;}
int intake_arrival_item(uint32_t item)
{return item&&rd32(g_mem,item)==ARRIVAL_TYPE&&rd32(g_mem,item+5)==ARRIVAL_MAGIC;}
void intake_arrival_news(uint32_t staff,uint32_t club,unsigned team,int age,int birthday)
{
 if(!staff||!club||team>=CLUB_TEAMS||age<12||rt_unwinding)return;
 uint32_t base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u),manager=rd32(g_mem,club+0xcf),store=rd32(g_mem,0xb7431cu);
 if(n<16||!base||!manager||!store||manager<base||(manager-base)%110u||(manager-base)/110u>=n)return;
 uint32_t manager_id=rd32(g_mem,manager),id=rd32(g_mem,staff);
 if(manager_id<n-16||manager_id>=n||manager!=base+manager_id*110u||id>=n||staff!=base+id*110u||rd32(g_mem,staff+0x39)!=club)return;
 if(!item_buffer)item_buffer=win_static_alloc(0x100);if(!name_buffer)name_buffer=win_static_alloc(128);if(!item_buffer||!name_buffer)return;
 memset(g_mem+name_buffer,0,128);uint32_t name_args[]={staff,name_buffer,128,1};native(0x53dba0u,0,4,name_args);if(rt_unwinding)return;
 uint32_t init[]={ARRIVAL_TYPE,0};native(0x77bbe0u,item_buffer,2,init);if(rt_unwinding)return;
 uint32_t values[]={ARRIVAL_MAGIC,id,rd32(g_mem,club),team,(uint32_t)age,birthday&&age==12,rd32(g_mem,staff+16),0};
 for(unsigned i=0;i<8;i++){uint32_t slot[]={i,values[i]};native(0x785790u,item_buffer,2,slot);if(rt_unwinding)return;}
 for(unsigned i=0;i<32;i++){uint32_t slot[]={8+i,rd32(g_mem,name_buffer+i*4u)};native(0x785790u,item_buffer,2,slot);if(rt_unwinding)return;}
 uint32_t delivery[]={item_buffer,manager,0};native(0x785d40u,store,3,delivery);
 if(!rt_unwinding)fprintf(stderr,"recomp: intake arrival news delivered: staff=%u manager=%u squad=%u age=%d\n",id,manager_id,team,age);
}
int intake_arrival_text(uint32_t item,uint32_t text,int full)
{
 if(!intake_arrival_item(item)||!text)return 0;
 if(!text_buffer)text_buffer=win_static_alloc(1024);if(!name_buffer)name_buffer=win_static_alloc(128);
 if(!text_buffer||!name_buffer)return 0;
 uint32_t id=rd32(g_mem,item+9),n=rd32(g_mem,0xae2364u),base=rd32(g_mem,0xae23bcu);
 uint32_t staff=base&&id<n?base+id*110u:0;
 const char *name=win_str(item+37);if(!memchr(name,0,128))name=ui_text("Player","Giocatore");
 int linkable=staff&&rd32(g_mem,staff)==id&&rd32(g_mem,staff+16)==rd32(g_mem,item+29);
 if(linkable){uint32_t args[]={staff,name_buffer,128,1};native(0x53dba0u,0,4,args);if(rt_unwinding)return 1;linkable=!strcmp(name,win_str(name_buffer));}
unsigned team=rd32(g_mem,item+17),age=rd32(g_mem,item+21);int birthday=rd32(g_mem,item+25)!=0;
 if(!full)snprintf(win_str(text_buffer),1024,ui_text("New arrival: %.127s","Nuovo arrivo: %.127s"),name);
 else if(birthday)snprintf(win_str(text_buffer),1024,ui_text("The player %.127s has joined the %s squad after turning 12.","Il giocatore %.127s \xe8 stato inserito nella squadra %s dopo aver compiuto 12 anni."),name,ui_squad_name(team));
 else snprintf(win_str(text_buffer),1024,ui_text("The player %.127s has joined the %s squad through historical intake (age %u).","Il giocatore %.127s \xe8 stato inserito nella squadra %s tramite l'intake storico (%u anni)."),name,ui_squad_name(team),age);
 native(0x4afa40u,text,0,NULL);if(rt_unwinding)return 1;
 uint32_t append[]={text_buffer};native(0x4ae770u,text,1,append);if(rt_unwinding)return 1;
 /* Text::add_link creates the same clickable overlay used by native news. */
 if(*name&&linkable){uint32_t link[]={item+37,0x7d7u,staff};native(0x4ae8a0u,text,3,link);}
 return 1;
}
