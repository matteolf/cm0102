#include "win.h"
#include "options.h"
#include "hidden_search.h"
#include "ui_strings.h"
extern const uint32_t rt_site_hidden_filter_tabs_area,rt_site_hidden_filter_body_area;
#define S 0xb74450u
#define TAB_ID 0x7e10u
#define MINUS_ID 0x7e11u
#define PLUS_ID 0x7e12u
#define VALUE_ID 0x7e13u
static struct Draft {uint32_t node,owner;unsigned list,epoch;uint16_t min[HIDDEN_SEARCH_COUNT];} drafts[16];
static int building;
static uint32_t scratch;
static uint32_t tabs[4],body[4];
static unsigned channel(void){return rd16(g_mem,0xb77c7au);}
static uint32_t display(void){unsigned c=channel();return c<16?rd32(g_mem,0xb74c4cu+c*0x300u):0;}
static uint32_t top(void){unsigned c=channel();return c<16?rd32(g_mem,S+0x7e2u+c*0x300u):0;}
static uint32_t call(uint32_t f,uint32_t self,unsigned n,const uint32_t *a){Cpu saved=cpu;cpu.ecx=self;uint32_t r=rt_callback(f,n,a);if(!rt_unwinding)cpu=saved;return r;}
static uint32_t slot(unsigned i){return call(0x7ff010u,S,1,&i);}
static void put_slot(unsigned i,uint32_t v){call(0x7ff270u,S,3,(uint32_t[]){i,v,0});}
static struct Draft *draft(int fresh)
{
 unsigned ch=channel();if(ch>=16)return NULL;struct Draft *d=drafts+ch;uint32_t node=top();
 if(fresh||d->node!=node||d->epoch!=hidden_search_epoch()){uint32_t session=slot(0);if(!session||rt_unwinding)return NULL;unsigned list=rd8(g_mem,session);if(list>=10)return NULL;d->node=node;d->epoch=hidden_search_epoch();d->list=list;d->owner=rd32(g_mem,session+1+list*0x2b0u);hidden_search_get(d->owner,list,d->min);}
 return d;
}
void hidden_search_area_before(void)
{
 if(!building)return;uint32_t site=rd32(g_mem,cpu.esp);
 uint32_t *r=site==rt_site_hidden_filter_tabs_area?tabs:site==rt_site_hidden_filter_body_area?body:NULL;
 if(r)for(unsigned i=0;i<4;i++)r[i]=rt_arg(i);
}
static uint32_t text(const char *s){win_put_str(scratch,s,160);return scratch;}
static void cell(uint32_t area,unsigned col,unsigned row,const char *label,uint32_t id,unsigned data,unsigned style,uint32_t background,unsigned flags,unsigned font,unsigned ink)
{
 uint32_t a[]={area,col,row,style,background,flags,font,ink,text(label),id,data};call(id?0x8040a0u:0x804100u,S,id?11:9,a);
}
static void draw_hidden(void)
{
 struct Draft *d=draft(0);if(!d||rt_unwinding)return;
 /* 0x81347d..0x8134a5, 0x814047..0x8142f0: native Attributes
  * includes a spacer column, font 2 labels/values and font 1 +/- buttons. */
 static const uint8_t weights[]={6,1,1,1,1,6,1,1,1};memcpy(g_mem+scratch+176,weights,sizeof weights);
 uint32_t a[]={body[0],body[1],body[2],body[3],9,scratch+176,16,0,1,0,UINT32_MAX};uint32_t grid=call(0x55fba0u,display(),11,a);
 /* Display CA/PA first without changing field IDs or saved criteria. */
 for(unsigned pos=0;pos<HIDDEN_SEARCH_COUNT&&!rt_unwinding;pos++){
  unsigned i=pos<2?11+pos:pos-2;
  unsigned col=(pos%2)*5,row=pos/2,v=d->min[i];char value[16];snprintf(value,sizeof value,"%u",v);
  unsigned ink=rd16(g_mem,v>1?0xaebdecu:0xae3154u);
  cell(grid,col,row,hidden_search_label(i),VALUE_ID,i,1,0,1,2,ink);
  cell(grid,col+1,row,"-",v>1?MINUS_ID:0,i,0x30,rd16(g_mem,0xae3150u),0xc,1,rd16(g_mem,0xae3184u));
  cell(grid,col+2,row,value,VALUE_ID,i,1,0,0xc,2,rd16(g_mem,v>1?0xaebdecu:0xdd6cc6u));
  cell(grid,col+3,row,"+",v<hidden_search_limit(i)?PLUS_ID:0,i,0x30,rd16(g_mem,0xae3150u),0xc,1,rd16(g_mem,0xae3184u));
 }
}
void o_00813210(void);
RT_WRAP(00813210, hidden_search_open)
{o_00813210();if(!rt_unwinding)draft(1);}
void o_008133a0(void);
RT_WRAP(008133a0, hidden_search_build)
{
 if(!scratch)scratch=win_static_alloc(192);
 if(!options_bool(OPT_HIDDEN_SEARCH)&&slot(2)==3)put_slot(2,2);
 building=1;memset(tabs,0,sizeof tabs);memset(body,0,sizeof body);o_008133a0();building=0;if(rt_unwinding)return;
 if(!options_bool(OPT_HIDDEN_SEARCH))return;
 Cpu result=cpu;unsigned page=slot(2);if(rt_unwinding)return;
 uint32_t width=(tabs[2]-tabs[0])/2,a[]={tabs[2],tabs[1],tabs[2]+width,tabs[3],1,0,1,0,1,0,UINT32_MAX};
 uint32_t tab=call(0x55fba0u,display(),11,a);
 cell(tab,0,0,"Nascoste",page==3?0:TAB_ID,3,page==3?0x70:0x30,rd16(g_mem,0xae317eu),0xc,1,rd16(g_mem,0xae3184u));
 if(page==3){
  /* Native Clear otherwise looks only at the original mask and is disabled
   * for hidden-only searches. Overlay its identical native button. */
  struct Draft *d=draft(0);int active=0;
  if(d)for(unsigned i=0;i<HIDDEN_SEARCH_COUNT;i++)active|=d->min[i]>1;
  if(active){
   uint32_t clear[]={646,tabs[1],771,tabs[3],1,0,1,0,1,0,UINT32_MAX};
   uint32_t ar=call(0x55fba0u,display(),11,clear);
   cell(ar,0,0,ui_text("Clear","Cancella"),2,0,0x30,rd16(g_mem,0xae317eu),0xc,1,rd16(g_mem,0xae3184u));
  }
  draw_hidden();
 }
 if(!rt_unwinding)cpu=result;
}
void o_00818100(void);
RT_WRAP(00818100, hidden_search_input)
{
 int clicked=(int16_t)rt_arg(0);uint32_t w=clicked>=0&&clicked<1200?display()+0xba95eu+8+(uint32_t)clicked*0x18cu:0;
 unsigned id=w?rd16(g_mem,w):rd16(g_mem,0xdd6bdeu),value=w?rd32(g_mem,w+0x40):0;if(!id)id=rd16(g_mem,0xdd6bdeu);struct Draft *d=draft(0);if(rt_unwinding)return;
 if(options_bool(OPT_HIDDEN_SEARCH)&&id==TAB_ID){put_slot(2,3);if(!rt_unwinding)rt_ret_cdecl(0xfffffff5u);return;}
 if(options_bool(OPT_HIDDEN_SEARCH)&&d&&(id==MINUS_ID||id==PLUS_ID||id==VALUE_ID)&&value<HIDDEN_SEARCH_COUNT){unsigned v=d->min[value];if(id==PLUS_ID&&v<hidden_search_limit(value))v++;if(id==MINUS_ID&&v>1)v--;if(id==VALUE_ID){unsigned limit=hidden_search_limit(value);v=limit==20?(v<10?10:v<15?15:v<20?20:1):(v>=limit?1:v<10?10:(v/10+1)*10);}d->min[value]=v;rt_ret_cdecl(0xfffffff5u);return;}
 if(options_bool(OPT_HIDDEN_SEARCH)&&d&&id==2&&slot(2)==3){for(unsigned i=0;i<HIDDEN_SEARCH_COUNT;i++)d->min[i]=1;rt_ret_cdecl(0xfffffff5u);return;}
 /* Native OK still applies the real 0x99-byte block and invalidates its cache.
  * Commit hidden criteria only on OK; Cancel leaves the committed copy alone. */
 struct Draft saved;if(d)saved=*d;o_00818100();if(rt_unwinding)return;
 if(options_bool(OPT_HIDDEN_SEARCH)&&d&&id==9&&cpu.eax==0xfffffff7u){hidden_search_set(saved.owner,saved.list,saved.min);d->node=0;}
 else if(d&&id==8)d->node=0;
}
void o_00807450(void);
RT_WRAP(00807450, hidden_search_candidate)
{
 if(!options_bool(OPT_HIDDEN_SEARCH)){o_00807450();return;}
 uint32_t filter=cpu.ecx,row=rt_arg(0),base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);
 if(filter>=0x10000u+0x1fau && row && base && n>=16){
  uint32_t search=filter-0x1fau,owner=rd32(g_mem,search),list=rd8(g_mem,search+4),id=rd32(g_mem,row+12);
  if(owner>=n-16&&owner<n&&list<10&&id<n&&!hidden_search_matches_for(owner,list,base+id*110u,rd8(g_mem,search+0x0a)==4)){
   if(!rt_unwinding)rt_ret_stdcall(0,1);return;
  }
 }
 o_00807450();
}

/* Rebuild the native cached result list on enable/disable, including loaded
 * screens and lists reopened at the same guest address in another career. */
void o_00804a40(void);
RT_WRAP(00804a40, hidden_search_option_cache)
{
 static struct {uint32_t session;unsigned epoch;int enabled;} seen[16];
 unsigned ch=channel();if(ch<16){uint32_t s=cpu.ecx;int enabled=options_bool(OPT_HIDDEN_SEARCH);
  if(seen[ch].session!=s||seen[ch].epoch!=hidden_search_epoch()||seen[ch].enabled!=enabled){
   if(s)wr32(g_mem,s+0x3634,0);
   seen[ch].session=s;seen[ch].epoch=hidden_search_epoch();seen[ch].enabled=enabled;
  }
 }
 o_00804a40();
}
