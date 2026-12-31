/* Right-click reuses an original profile node and its original Actions widgets
 * and input handler. Only the native popup is drawn over the previous screen;
 * no contract/transfer/scout command is reimplemented or granted extra rights. */
#include "win.h"
#include "player_actions.h"
#include "shirt_numbers.h"
#include "player_visibility.h"
#include "club_teams.h"
#include "youth_runtime.h"
#include "youth_settings.h"
#include "youth_leagues_runtime.h"
#include "ui_strings.h"
#include "attribute_trends.h"
#include "options.h"
#include "role_editor.h"
#include "player_market.h"
#include <stdlib.h>
#define S 0xb74450u
#define MOVE_ID 0x7dc9u
#define ROLE_ID 0x7e70u
#define MARKET_ID 0x7e71u
#define NUMBER_ID 0x7dcau
#define OPEN_ID 0x7dc8u
#define NO_POPUP UINT32_MAX
#define AREA_SIZE 0xbf1u
#define WIDGET_SIZE 0x18cu
extern const uint32_t rt_site_main_poll,rt_site_profile_background;
typedef struct {
    uint32_t node,person,popup,button,pixels,size,pitch,height;
    int x,y,overlay,show;
    unsigned char *background;
} Context;
static Context contexts[16],*building;
static uint32_t root_popup,root_button,pending,saved_hook,saved_id;
static unsigned pending_channel;
static uint32_t labels[2][CLUB_TEAMS], move_labels[2];
static uint32_t menu_node,menu_display,number_button,role_button,market_button;
static unsigned channel(void){return (uint16_t)rd16(g_mem,S+0x382a);}
static uint32_t top(void){unsigned c=channel();return c<16?rd32(g_mem,S+0x7e2+c*0x300):0;}
static uint32_t display(void){unsigned c=channel();return c<16?rd32(g_mem,S+0x7fc+c*0x300):0;}
static uint32_t call(uint32_t fn,uint32_t self,int n,const uint32_t *args)
{Cpu saved=cpu;cpu.ecx=self;uint32_t v=rt_callback(fn,n,args);if(!rt_unwinding)cpu=saved;return v;}
static uint32_t slot(unsigned i){return call(0x7ff010,S,1,&i);}
static Context *context(void)
{unsigned ch=channel();if(ch>=16)return NULL;Context *c=contexts+ch;return c->overlay&&c->node==top()?c:NULL;}
static void discard(Context *c){free(c->background);*c=(Context){0};}
static int player(uint32_t p)
{return p>=0x10000u&&p<0xfff00000u&&rd32(g_mem,p)<rd32(g_mem,0xae2364u)&&rd32(g_mem,p+0x61)&&player_is_visible(p);}
static uint32_t widget(uint32_t d,unsigned i){return d+0xba95eu+8+i*WIDGET_SIZE;}
static uint32_t area(uint32_t d,unsigned i){return d+4+i*AREA_SIZE;}
static int inside(uint32_t w,int x,int y)
{return x>=(int32_t)rd32(g_mem,w+8)&&x<=(int32_t)rd32(g_mem,w+0x10)&&y>=(int32_t)rd32(g_mem,w+0xc)&&y<=(int32_t)rd32(g_mem,w+0x14);}
static int visible_widget(uint32_t d,unsigned index,int x,int y)
{
    uint32_t w=widget(d,index);unsigned parent=rd16(g_mem,w+0x72);
    if(parent==0xffffu){
        unsigned n=rd16(g_mem,d+0x12f4f8u);
        for(unsigned i=0;i<n&&i<1200;i++)if(rd16(g_mem,d+0x12eb96u+i*2)==index)return 1;
        return 0;
    }
    if(parent>=rd16(g_mem,d+0x12e99eu))return 0;
    uint32_t a=area(d,parent),flags=rd32(g_mem,a+0x18);
    if((flags&0x80000u)||((flags&0x100u)&&!rd32(g_mem,a+0xbe9)))return 0;
    unsigned n=rd16(g_mem,d+0x12f4f6u);int listed=0;
    for(unsigned i=0;i<n&&i<250;i++)if(rd16(g_mem,d+0x12e9a2u+i*2)==parent){listed=1;break;}
    return listed&&x>=(int32_t)rd32(g_mem,a)&&x<=(int32_t)rd32(g_mem,a+8)&&y>=(int32_t)rd32(g_mem,a+4)&&y<=(int32_t)rd32(g_mem,a+0xc);
}
static int capture(Context *c)
{
    uint32_t s=rd32(g_mem,0xaebde4u);if(!s)return 0;
    c->pixels=rd32(g_mem,s+0x14);c->pitch=rd32(g_mem,s+0x10);c->height=rd32(g_mem,s+0xc);
    uint64_t n=(uint64_t)c->pitch*c->height;
    if(!c->pixels||!n||n>128u*1024u*1024u||(uint64_t)c->pixels+n>UINT32_MAX)return 0;
    c->background=malloc((size_t)n);if(!c->background)return 0;
    c->size=(uint32_t)n;memcpy(c->background,g_mem+c->pixels,c->size);return 1;
}
static void restore(Context *c)
{
    uint32_t s=rd32(g_mem,0xaebde4u);
    if(s&&rd32(g_mem,s+0x14)==c->pixels&&rd32(g_mem,s+0x10)==c->pitch&&rd32(g_mem,s+0xc)==c->height)
        memcpy(g_mem+c->pixels,c->background,c->size);
}
static void open_hook(void)
{
    wr32(g_mem,S+0x37ee,saved_hook);wr32(g_mem,S+0x37f2,saved_id);wr16(g_mem,0xdd6bdeu,0);
    unsigned ch=channel();if(ch!=pending_channel||!player(pending)){rt_ret_cdecl(0);return;}
    Context *c=contexts+ch;discard(c);c->person=pending;c->x=(int32_t)rd32(g_mem,0xb67a20u);c->y=(int32_t)rd32(g_mem,0xb67a14u);
    int snap=capture(c);uint32_t before=top(),args[]={pending,1,1,0,0};call(0x8702a0u,0,5,args);
    if(rt_unwinding){discard(c);return;}
    if(top()!=before&&snap){c->node=top();c->overlay=1;}else discard(c);
    rt_ret_cdecl(0);
}
int player_actions_before_poll(uint32_t ret,uint32_t d)
{
    if(ret!=rt_site_main_poll||d!=display()||!d||context()||!rd32(g_mem,0xb67a38u)||!rd32(g_mem,0xb67a1cu)||rd32(g_mem,d)!=0)return 0;
    int x=(int32_t)rd32(g_mem,0xb67a20u),y=(int32_t)rd32(g_mem,0xb67a14u);
    unsigned count=rd16(g_mem,d+0x12e9a0u);if(count>1200)count=1200;
    for(unsigned j=count;j>0;j--){uint32_t w=widget(d,j-1),id=rd16(g_mem,w);
        if(id!=0x7d7&&id!=0x7d8&&!(id>=0x7da&&id<=0x7dd)&&id!=0x7e7)continue;
        uint32_t person=rd32(g_mem,w+0x40);
        if(!(rd32(g_mem,w+4)&2)||!inside(w,x,y)||!visible_widget(d,j-1,x,y)||!player(person))continue;
        pending=person;pending_channel=channel();saved_hook=rd32(g_mem,S+0x37ee);saved_id=rd32(g_mem,S+0x37f2);
        wr32(g_mem,S+0x37ee,rt_host_fn("player_actions_open",open_hook));wr32(g_mem,S+0x37f2,OPEN_ID);wr16(g_mem,0xdd6bdeu,OPEN_ID);
        /* Consume this right click so it cannot become the original Back. */
        wr32(g_mem,0xb67a38u,0);wr32(g_mem,0xb67a1cu,0);return 1;
    }
    return 0;
}
/* Capture the original top-right Actions popup, independent of language or
 * which native commands ownership/contract state make available. */
int player_actions_area_before(void)
{
    uint32_t ret=rd32(g_mem,cpu.esp);if(!building||ret<0x870700u||ret>=0x87a510u||rt_arg(8)!=0x130u||rt_arg(10)>=1200)return 0;
    uint32_t w=widget(display(),rt_arg(10));
    return rd32(g_mem,w+8)>=rt_screen_w*4/5&&rd32(g_mem,w+0xc)<rt_screen_h/20;
}
void player_actions_area_after(int candidate)
{if(candidate&&!rt_unwinding){root_popup=(uint16_t)cpu.eax;root_button=rd16(g_mem,area(display(),root_popup)+0x20e);}}
static uint32_t item(uint32_t popup,uint32_t label,uint32_t id,uint32_t data)
{
    uint32_t a[]={2,0,0,0,0,0,0,0x10,rd16(g_mem,0xae31aau),rd16(g_mem,0xaebdecu),1,1,rd16(g_mem,0xaebdeau),label,0,id,data,popup};
    return call(0x55f990u,display(),18,a);
}
static uint32_t submenu(uint32_t popup,uint32_t label)
{
 uint32_t button=item(popup,label,0,0);
 if(rt_unwinding||button>=1200)return UINT32_MAX;
 uint32_t a[]={0,0,0,0,0,0,0,0,0x130,rd16(g_mem,0xae31aau),button};
 return call(0x55fba0u,display(),11,a);
}
static void numbers(uint32_t popup)
{
 static uint32_t headings[2], removals[2], groups[2][2], labels[51];
 unsigned language=ui_is_italian();
 if(!headings[language]){
  headings[language]=rt_alloc_str(ui_text("Edit squad numbers", "Modifica numeri"));
  removals[language]=rt_alloc_str(ui_text("No number", "Nessun numero"));
  groups[language][0]=rt_alloc_str(ui_text("Numbers 1 - 25", "Numeri 1 - 25"));
  groups[language][1]=rt_alloc_str(ui_text("Numbers 26 - 50", "Numeri 26 - 50"));
 }
 if(!labels[1])for(unsigned n=1;n<=50;n++){char text[32];snprintf(text,sizeof text,"%u",n);labels[n]=rt_alloc_str(text);}
 uint32_t root=submenu(popup,headings[language]);if(rt_unwinding||root==UINT32_MAX)return;
 number_button=rd16(g_mem,area(display(),root)+0x20e);
 item(root,removals[language],NUMBER_ID,0);
 /* Each original popup supports at most 30 entries. */
 for(unsigned g=0;g<2&&!rt_unwinding;g++){
  uint32_t range=submenu(root,groups[language][g]);if(rt_unwinding||range==UINT32_MAX)return;
  for(unsigned n=g*25+1;n<=g*25+25&&!rt_unwinding;n++)item(range,labels[n],NUMBER_ID,n);
 }
}
static void role_commands(uint32_t person,uint32_t parent)
{
 if(!options_bool(OPT_ROLE_EDITOR))return;
 static struct {
  uint32_t title, restore, whole, roles[8], lanes[5], all_sides;
 } labels[2];
 unsigned language=ui_is_italian();
 if(!labels[language].title){
  labels[language].title=rt_alloc_str(ui_text("Edit positions", "Modifica ruoli"));
  labels[language].restore=rt_alloc_str(ui_text("Restore removed positions", "Ripristina tutti i ruoli rimossi"));
  labels[language].whole=rt_alloc_str(ui_text("Remove entire position", "Rimuovi tutto il ruolo"));
  labels[language].all_sides=rt_alloc_str(ui_text("Remove side from all positions", "Rimuovi lato da tutti i ruoli"));
  static const char *const rs[2][8]={
   {"Goalkeeper","Sweeper","Defender","Defensive midfielder","Midfielder","Attacking midfielder","Forward / Striker","Wing-back"},
   {"Portiere","Libero","Difensore","Centrocampista difensivo","Centrocampista","Centrocampista offensivo","Attaccante / Punta","Fluidificante"},
  };
  static const char *const ls[2][5]={
   {"Left","Centre-left","Centre","Centre-right","Right"},
   {"Sinistra","Centro-sinistra","Centro","Centro-destra","Destra"},
  };
  for(unsigned i=0;i<8;i++)labels[language].roles[i]=rt_alloc_str(rs[language][i]);
  for(unsigned i=0;i<5;i++)labels[language].lanes[i]=rt_alloc_str(ls[language][i]);
 }
 uint32_t root=submenu(parent,labels[language].title);if(root==UINT32_MAX||rt_unwinding)return;
 role_button=rd16(g_mem,area(display(),root)+0x20e);
 uint32_t data=rd32(g_mem,person+0x61);const unsigned off[]={0xf,0x10,0x11,0x12,0x13,0x14,0x15,0x16};
 for(unsigned r=0;r<8&&!rt_unwinding;r++)if(rd8(g_mem,data+off[r])>=10){
  int available=0;for(unsigned l=0;l<5;l++)if((r||l==2)&&role_editor_allowed(person,r,l)&&(!r||rd8(g_mem,data+(l==0?0x18:l==4?0x17:0x19))>=10))available++;
  if(!available)continue;uint32_t sub=submenu(root,labels[language].roles[r]);if(sub==UINT32_MAX||rt_unwinding)return;
  item(sub,labels[language].whole,ROLE_ID,r*6+5);
  for(unsigned l=0;l<5&&!rt_unwinding;l++)if((r||l==2)&&role_editor_allowed(person,r,l)&&(!r||rd8(g_mem,data+(l==0?0x18:l==4?0x17:0x19))>=10))item(sub,labels[language].lanes[l],ROLE_ID,r*6+l);
 }
 uint32_t sub=submenu(root,labels[language].all_sides);if(sub==UINT32_MAX||rt_unwinding)return;
 for(unsigned l=0;l<5&&!rt_unwinding;l++)item(sub,labels[language].lanes[l],ROLE_ID,48+l);
 if(role_editor_changed(person))item(root,labels[language].restore,ROLE_ID,54);
}
static void destinations(uint32_t person,uint32_t popup)
{
    uint32_t club=person?rd32(g_mem,person+0x39):0;if(!club||!player(person))return;
    uint32_t owner[]={club,0,1};if(!call(0x600c90u,0,3,owner)||rt_unwinding)return;
    unsigned language=ui_is_italian();
    if(!move_labels[language])move_labels[language]=rt_alloc_str(ui_text("Squads", "Squadre"));
    uint32_t d=display(),root=area(d,popup),button=UINT32_MAX;
    unsigned n=rd16(g_mem,root+0xb74);
    for(unsigned i=0;i<n&&i<1200;i++){
        unsigned id=rd16(g_mem,root+0x212+i*2);if(id>=1200)continue;
        uint32_t w=widget(d,id);if(rd16(g_mem,w)==3){button=id;break;}
    }
    /* Reserve native rows for number, market and optional role entries. Remove
     * only blank separators when a native menu already uses all 30 rows. */
    unsigned cap=30-3-(options_bool(OPT_ROLE_EDITOR)?1:0);
    unsigned kept=0,removed=0;uint32_t step=n?(rd32(g_mem,root+0xc)-rd32(g_mem,root+4))/n:0;
    for(unsigned i=0;i<n&&i<1200;i++){
        unsigned id=rd16(g_mem,root+0x212+i*2);uint32_t w=widget(d,id);
        if(id==button){removed++;wr16(g_mem,w,0);wr16(g_mem,w+0x72,UINT16_MAX);continue;}
        if(n-removed>cap && !rd16(g_mem,w) && !g_mem[w+0x78] && rd16(g_mem,w+0x74)==UINT16_MAX){removed++;wr16(g_mem,w+0x72,UINT16_MAX);continue;}
        wr16(g_mem,root+0x212+kept++*2,(uint16_t)id);wr32(g_mem,w+0x1c,kept-1);
    }
    if(removed){wr16(g_mem,root+0xb74,(uint16_t)kept);wr8(g_mem,root+0xbac,(uint8_t)kept);wr32(g_mem,root+0xc,rd32(g_mem,root+0xc)-removed*step);}
    button=item(popup,move_labels[language],0,0);
    if(rt_unwinding||button>=1200)return;
    uint32_t a[]={0,0,0,0,0,0,0,0,0x130,rd16(g_mem,0xae31aau),button};uint32_t sub=call(0x55fba0u,d,11,a);
    int age=(int16_t)rd16(g_mem,person+0x18);
    for(unsigned t=0;t<CLUB_TEAMS&&!rt_unwinding;t++)if(youth_category_enabled_for(club,t)&&club_team_eligible(t,age)&&(t>=CLUB_U20||!player_academy_locked(person))&&(t<CLUB_U20||youth_club_accessible(club))){
        if(!labels[language][t])labels[language][t]=rt_alloc_str(ui_squad_name(t));
        item(sub,labels[language][t],MOVE_ID,t);
    }
    if(!rt_unwinding)numbers(popup);
    if(!rt_unwinding&&player_market_can_offer(person)){
        static uint32_t heading[2], sale[2], loan[2];
        if(!heading[language]){
            heading[language]=rt_alloc_str(ui_text("Transfers", "Trasferimenti"));
            sale[language]=rt_alloc_str(ui_text("Offer for transfer", "Offri in trasferimento"));
            loan[language]=rt_alloc_str(ui_text("Offer on loan", "Offri in prestito"));
        }
        uint32_t market=submenu(popup,heading[language]);
        if(!rt_unwinding&&market!=UINT32_MAX){
            market_button=rd16(g_mem,area(d,market)+0x20e);
            item(market,sale[language],MARKET_ID,PLAYER_MARKET_TRANSFER);
            item(market,loan[language],MARKET_ID,PLAYER_MARKET_LOAN);
        }
    }
    if(!rt_unwinding)role_commands(person,popup);
    if(rt_unwinding)return;
    /* Native list order and local row keys agree; native popup layout then
     * calculates text size, hit boxes and scrolling normally. Release = ID 9
     * (0x87207d text / 0x872160 item), independent of UI language. */
    unsigned ordered[30],k=0;ordered[k++]=button;
    n=rd16(g_mem,root+0xb74);int number_added=0,market_added=0;
    for(unsigned i=0;i<n&&k<30;i++){
        unsigned id=rd16(g_mem,root+0x212+i*2);
        if(id==button||id==number_button||id==role_button||id==market_button)continue;
        if(rd16(g_mem,widget(d,id))==9&&number_button<1200&&k<29){ordered[k++]=number_button;number_added=1;}
        ordered[k++]=id;
        if(rd16(g_mem,widget(d,id))==5&&market_button<1200&&k<30){ordered[k++]=market_button;market_added=1;}
    }
    if(!market_added&&market_button<1200&&k<30)ordered[k++]=market_button;
    if(!number_added&&number_button<1200&&k<30)ordered[k++]=number_button;
    if(role_button<1200&&k<30)ordered[k++]=role_button;
    for(unsigned i=0;i<k;i++){wr16(g_mem,root+0x212+i*2,(uint16_t)ordered[i]);wr32(g_mem,widget(d,ordered[i])+0x1c,i);}

}
void o_00870700(void);
/* Native profile heading call 0x871000, before widgets copy its text. */
uint32_t player_actions_heading(uint32_t original)
{
    if(rd32(g_mem,cpu.esp)!=0x871005u)return original;
    uint32_t person=slot(0),club=person?rd32(g_mem,person+0x39):0;unsigned assigned;
    if(!club||(!player_academy_locked(person)&&!club_team_assigned(rd32(g_mem,club),rd32(g_mem,person),&assigned)))return original;
    assigned=player_squad_current(club,person,CLUB_FIRST);
    static uint32_t text;if(!text)text=rt_alloc_zero(640);
    uint32_t name[]={person,text,192,0};call(0x53dba0u,0,4,name);if(rt_unwinding)return original;
    uint32_t cn[]={club,0,text+192,192,3,1};call(0x542100u,0,6,cn);if(rt_unwinding)return original;
    snprintf(win_str(text+384),256,"%.100s (%.100s - %s)",win_str(text),win_str(text+192),ui_squad_name(assigned));
    return text+384;
}
/* Player/club headings use comp_text, not the plain 0x803f30 path above.
 * Replace only the suffix after the club link; keep native player/club tokens,
 * jersey number and link metadata intact. The renderer borrows this string. */
uint32_t player_actions_linked_heading(uint32_t original)
{
    uint32_t ret=rd32(g_mem,cpu.esp);
    if(ret!=0x870cdeu&&ret!=0x870d37u&&ret!=0x870e29u&&ret!=0x870f67u)return original;
    if(!original||!memchr(g_mem+original,0,1536))return original;
    const char *source=win_str(original);
    uint32_t person=slot(0),club=person?rd32(g_mem,person+0x39):0;unsigned team;
    if(!club||!player(person)||(!player_academy_locked(person)&&!club_team_assigned(rd32(g_mem,club),rd32(g_mem,person),&team)))return original;
    team=player_squad_current(club,person,CLUB_FIRST);
    static uint32_t text;if(!text)text=rt_alloc_zero(2048);if(!text)return original;
    const char *club_link=strstr(source," - club>");
    if(club_link){
        const char *end=club_link+strlen(" - club>"),*close=strchr(end,')');
        if(!close)return original;
        const char *marker=NULL,*at=end;
        while((at=strstr(at,"{}"))&&at<close){marker=at;at+=2;}
        /* Some native formats omit the trailing {} delimiter entirely. */
        size_t prefix=(size_t)((marker?marker+2:end)-source);
        snprintf(win_str(text),2048,"%.*s%s%s%s",(int)prefix,source,team==CLUB_FIRST?"":" ",team==CLUB_FIRST?"":ui_squad_name(team),close);
    }else{
        /* Plain headings have no rich club token. Match the actual club name
         * before replacing its squad suffix; preserve the player/jersey text. */
        const char *open=strrchr(source,'('),*close=open?strchr(open+1,')'):NULL;
        if(!close)return original;
        uint32_t args[]={club,0,text+1536,256,3,1};call(0x542100u,0,6,args);
        if(rt_unwinding)return original;
        const char *name=win_str(text+1536);size_t n=strlen(name);
        if(!n||strncasecmp(open+1,name,n)||(open+1+n<close&&open[1+n]!=' '))return original;
        snprintf(win_str(text),1536,"%.*s%s%s%s%s",(int)(open+1-source),source,name,team==CLUB_FIRST?"":" ",team==CLUB_FIRST?"":ui_squad_name(team),close);
    }
    return text;
}
RT_WRAP(00870700, player_actions_profile_build)
{
    attribute_trends_begin(0); /* tabs without attributes must not reuse old widget arrows */
    Context marker={0};Context *c=context(),*old=building;building=c?c:&marker;root_popup=NO_POPUP;root_button=NO_POPUP;
    o_00870700();if(rt_unwinding){building=old;return;}
    Cpu result=cpu;uint32_t popup=root_popup,button=root_button;
    number_button=role_button=market_button=UINT32_MAX;
    if(popup!=NO_POPUP)destinations(slot(0),popup);
    menu_node=top();menu_display=display();
    building=old;if(rt_unwinding)return;
    if(c&&popup!=NO_POPUP&&button<1200){
        restore(c);uint32_t d=display();c->popup=popup;c->button=button;
        /* Keep native popup areas and their item widgets; remove the profile's
         * ordinary areas/buttons from drawing and hit testing of this overlay. */
        unsigned n=rd16(g_mem,d+0x12f4f6u),kept=0;
        for(unsigned i=0;i<n;i++){unsigned id=rd16(g_mem,d+0x12e9a2u+i*2);if(rd32(g_mem,area(d,id)+0x18)&0x100u)wr16(g_mem,d+0x12e9a2u+kept++*2,(uint16_t)id);}
        wr16(g_mem,d+0x12f4f6u,(uint16_t)kept);wr16(g_mem,d+0x12f4f8u,0);
        uint32_t w=widget(d,button);wr32(g_mem,w+8,c->x);wr32(g_mem,w+0x10,c->x+1);wr32(g_mem,w+0xc,c->y);wr32(g_mem,w+0x14,c->y+1);
        c->show=1;
    }else if(c)discard(c); /* unsupported profile: retain its normal native view */
    if(!rt_unwinding)cpu=result;
}
/* Display::draw_screen first resets every popup. Open the context menu only
 * AFTER that original pass, exactly as a normal mouse-open does. */
void o_0055f300(void);
RT_WRAP(0055f300, player_actions_context_draw)
{
    uint32_t d=cpu.ecx;o_0055f300();if(rt_unwinding)return;
    Context *c=context();if(c&&c->show&&d==display()){
        Cpu result=cpu;c->show=0;call(0x402d10u,area(d,c->popup),0,NULL);
        if(!rt_unwinding){wr32(g_mem,d,1);wr16(g_mem,d+0x12f52du,(uint16_t)c->popup);cpu=result;}
    }
}
void o_005e3fd0(void);
RT_WRAP(005e3fd0, player_actions_overlay_background)
{
    /* Suppress only Display::draw_screen's background image, keeping the
     * underlying roster pixels and the native popup's own images intact. */
    if(context()&&rd32(g_mem,cpu.esp)==rt_site_profile_background){rt_ret_cdecl(0);return;}
    o_005e3fd0();
}
void o_00888260(void);
RT_WRAP(00888260, player_actions_profile_input)
{
    Context *c=context();uint32_t d=display();int w=(int16_t)rt_arg(0);
    uint32_t id=w>=0&&w<1200?rd16(g_mem,widget(d,(unsigned)w)):0;
    if(id==MARKET_ID){
        uint32_t person=slot(0),kind=rd32(g_mem,widget(d,(unsigned)w)+0x40);
        int ok=player_market_offer(person,kind);if(rt_unwinding)return;
        static uint32_t title[2], done[2], failed[2];
        unsigned language=ui_is_italian();
        if(!title[language]){
            title[language]=rt_alloc_str(ui_text("Offer to clubs", "Offri ad altre squadre"));
            done[language]=rt_alloc_str(ui_text(
                "The offer is being sent to clubs. Interested clubs will respond through normal negotiations. Transfer offers use the current asking price.",
                "Invio della proposta ai club avviato. Le squadre interessate risponderanno tramite le normali trattative. Il trasferimento usa il prezzo richiesto."));
            failed[language]=rt_alloc_str(ui_text(
                "The offer is unavailable. Check the contract, that you manage the player's club and that the player is not already on loan.",
                "Operazione non disponibile. Verifica il contratto, la squadra gestita e che il giocatore non sia gi\xe0 in prestito."));
        }
        call(0x5e8290u,0,3,(uint32_t[]){title[language],ok?done[language]:failed[language],0});if(rt_unwinding)return;
        if(c)discard(c);rt_ret_cdecl(c?0xfffffffeu:0xfffffff5u);return;
    }
    if(id==ROLE_ID){
        uint32_t person=slot(0),club=person?rd32(g_mem,person+0x39):0,code=rd32(g_mem,widget(d,(unsigned)w)+0x40);
        uint32_t owner[]={club,0,1};int ok=0;
        if(options_bool(OPT_ROLE_EDITOR)&&player(person)&&club&&call(0x600c90u,0,3,owner)&&!rt_unwinding)
            ok=code==54?role_editor_restore(person):code<53?role_editor_remove(person,code/6,code%6):0;
        if(rt_unwinding)return;
        if(!ok){
            static uint32_t title[2], message[2];
            unsigned language=ui_is_italian();
            if(!title[language]){
                title[language]=rt_alloc_str(ui_text("Edit positions", "Modifica ruoli"));
                message[language]=rt_alloc_str(ui_text(
                    "The edit could not be applied. Keep at least one valid position and make sure you manage the player's club.",
                    "Modifica non applicata. Deve restare almeno una posizione valida. Verifica di gestire la squadra del giocatore."));
            }
            call(0x5e8290u,0,3,(uint32_t[]){title[language],message[language],0});if(rt_unwinding)return;
        }
        fprintf(stderr,"recomp: role edit: staff=%u command=%u %s\n",person?rd32(g_mem,person):UINT32_MAX,code,ok?"accepted":"rejected");
        if(c)discard(c);rt_ret_cdecl(c?0xfffffffeu:0xfffffff5u);return;
    }
    if(id==NUMBER_ID){
        uint32_t person=slot(0),club=person?rd32(g_mem,person+0x39):0;
        unsigned number=rd32(g_mem,widget(d,(unsigned)w)+0x40);
        int ok=shirt_number_change(club,person,number);
        if(rt_unwinding)return;
        fprintf(stderr,"recomp: shirt number change: staff=%u number=%u %s\n",person?rd32(g_mem,person):UINT32_MAX,number,ok?"accepted":"rejected");
        if(c)discard(c);rt_ret_cdecl(c?0xfffffffeu:0xfffffff5u);return;
    }
    if(id==MOVE_ID){uint32_t person=slot(0),team=rd32(g_mem,widget(d,(unsigned)w)+0x40),club=person?rd32(g_mem,person+0x39):0;
        int ok=team<CLUB_TEAMS&&(team<CLUB_U20||youth_club_accessible(club))&&club_team_move_guest(club,person,team);
        if(rt_unwinding)return;
        fprintf(stderr,"recomp: player squad move: staff=%u team=%u %s\n",person?rd32(g_mem,person):UINT32_MAX,team,ok?"accepted":"rejected");
        if(c)discard(c);rt_ret_cdecl(c?0xfffffffeu:0xfffffff5u);return;
    }
    if(c&&w<0&&rd32(g_mem,d)==0){discard(c);rt_ret_cdecl(0xfffffffeu);return;}
    int action=c&&w>=0&&id; /* native popup command, not its submenu opener */
    uint32_t old_node=top();o_00888260();if(rt_unwinding)return;
    if(action&&c){uint32_t result=cpu.eax;discard(c);
        /* A native action may await a confirmation/scout response in profile
         * slots even without pushing another screen. Keep its real parent and
         * original return code; rebuild a plain zero-result profile so hidden
         * overlay controls cannot remain as invisible hit targets. */
        if(top()==old_node&&result==0)cpu.eax=0xfffffff5u;
    }
}
void o_0088b8a0(void);
RT_WRAP(0088b8a0, player_actions_profile_leave)
{Context *c=context();if(c)discard(c);menu_node=menu_display=0;o_0088b8a0();}

/* Area::popup_position, thiscall (int *x, int *y), ret 8. The native
 * calculation chooses downward placement for 0x130 children. Keep its layout,
 * visibility, scroll and owner links; place only this profile's descendants
 * beside their actual parent, including native submenus. */
void o_00403760(void);
RT_WRAP(00403760,player_actions_popup_position)
{
 uint32_t self=cpu.ecx,x=rt_arg(0),y=rt_arg(1),d=display();
 o_00403760();if(rt_unwinding||!menu_node||menu_node!=top()||d!=menu_display||root_popup==NO_POPUP)return;
 uint32_t first=area(d,0);if(self<first||(self-first)%AREA_SIZE)return;
 unsigned id=(self-first)/AREA_SIZE,total=rd16(g_mem,d+0x12e99e);
 if(id>=total||id==root_popup)return;
 unsigned owner=rd16(g_mem,self+0x20e);if(owner>=1200)return;
 unsigned parent=rd16(g_mem,widget(d,owner)+0x72),walk=parent;int found=0;
 for(unsigned depth=0;depth<16&&walk<total;depth++){
  if(walk==root_popup){found=1;break;}
  unsigned w=rd16(g_mem,area(d,walk)+0x20e);if(w>=1200)break;walk=rd16(g_mem,widget(d,w)+0x72);
 }
 if(!found)return;
 int width=(int32_t)rd32(g_mem,self+8)-(int32_t)rd32(g_mem,self),height=(int32_t)rd32(g_mem,self+12)-(int32_t)rd32(g_mem,self+4);
 int left=(int32_t)rd32(g_mem,area(d,parent))-width-3,top_y=(int32_t)rd32(g_mem,widget(d,owner)+0xc);
 if(left<0)left=0;if(top_y+height>=rt_screen_h)top_y=rt_screen_h-height-1;if(top_y<0)top_y=0;
 wr32(g_mem,x,(uint32_t)left);wr32(g_mem,y,(uint32_t)top_y);
}
