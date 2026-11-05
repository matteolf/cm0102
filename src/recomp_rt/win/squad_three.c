/* Three adjacent player lists on the original club squad tab. The checked
 * site runs after the original roster query, so its team, filters and sort
 * remain authoritative. The original header, Assistant and Filter controls,
 * profile links and selection handlers are retained. Names are paged in
 * three columns; no player is dropped at 50 or at a page boundary. */
#include "win.h"
#include "options.h"
#include <stdio.h>
#include <stdlib.h>
#define SCREENS 0xb74450u
#define PAGE_ID 0x7d73u
static uint32_t scratch,last_club,last_team,page,pages,press=UINT32_MAX;
static uint32_t call(uint32_t fn,uint32_t self,int n,const uint32_t *args)
{
    if(rt_unwinding)return 0;
    Cpu saved=cpu;cpu.ecx=self;
    uint32_t r=rt_callback(fn,n,args);
    if(!rt_unwinding)cpu=saved;
    return r;
}
static uint32_t slot(uint32_t n){return call(0x7ff010u,SCREENS,1,&n);}
static uint32_t display(void){return rd32(g_mem,0xb74c4cu+(uint32_t)(int32_t)(int16_t)rd16(g_mem,0xb77c7au)*0x300u);}
static uint32_t text(const char *s){snprintf(win_str(scratch),128,"%s",s);return scratch;}
static uint32_t area(int x1,int y1,int x2,int y2,uint32_t columns,uint32_t rows)
{
    wr8(g_mem,scratch+128,1);wr8(g_mem,scratch+129,7);
    uint32_t a[]={(uint32_t)x1,(uint32_t)y1,(uint32_t)x2,(uint32_t)y2,columns,columns==2?scratch+128:0,rows,0,2,0,UINT32_MAX};
    return call(0x55fba0u,display(),11,a);
}
static void cell(uint32_t a,uint32_t column,uint32_t row,const char *s,uint32_t id,uint32_t data)
{
    if(id){uint32_t v[]={a,column,row,1,0,0xc,1,rd16(g_mem,0xae3184u),text(s),id,data};call(0x8040a0u,SCREENS,11,v);}
    else{uint32_t v[]={a,column,row,1,0,1,1,rd16(g_mem,0xae3184u),text(s)};call(0x804100u,SCREENS,9,v);}
}
uint32_t rt_squad_three_enabled(void){return options_bool(OPT_THREE_COLUMN_SQUADS);}
uint32_t rt_squad_three_build(uint32_t list,int top,int bottom)
{
    if(!scratch)scratch=rt_alloc_zero(144);
    uint32_t club=slot(0),team=slot(1),view=slot(7);
    if(rt_unwinding)return UINT32_MAX;
    if(club!=last_club || team!=last_team){last_club=club;last_team=team;page=0;}
    uint32_t *staff=NULL,n=0,capacity=0;
    /* Match the original renderer at 0x45ae48..0x45ae5e: rewind the
     * packed LLIST cursor to its head. Peek does not initialise it. */
    wr32(g_mem,list+0xau,rd32(g_mem,list+2u));
    while(call(0x68d2e0u,list,0,NULL)) {
        if(rt_unwinding){free(staff);return UINT32_MAX;}
        uint32_t entry=call(0x68d1b0u,list,0,NULL);
        if(rt_unwinding){free(staff);return UINT32_MAX;}
        uint32_t person=rd32(g_mem,entry);
        if(!person || !rd32(g_mem,person+0x61))continue;
        if(n==capacity){uint32_t cap=capacity?capacity*2:64;uint32_t *next=realloc(staff,(size_t)cap*sizeof *next);if(!next)rt_fatal("cannot allocate three-column squad");staff=next;capacity=cap;}
        staff[n++]=person;
        /* The original renderer refreshes every player's current training. */
        uint32_t refresh[]={person,0};call(0x8b1750u,rd32(g_mem,0xde1f44u),2,refresh);
        if(rt_unwinding){free(staff);return UINT32_MAX;}
    }
    if(rt_unwinding){free(staff);return UINT32_MAX;}
    int y1=top+58,y2=bottom-36;
    uint32_t rows=y2>y1?(uint32_t)(y2-y1)/20:1;
    if(!rows)rows=1;
    uint32_t per_page=rows*3;
    pages=n?(n+per_page-1)/per_page:1;if(page>=pages)page=pages-1;
    uint32_t own_args[]={club,0,1};int own=call(0x600c90u,0,3,own_args)!=0;
    uint32_t first=UINT32_MAX;
    for(uint32_t column=0;column<3;column++) {
        int x1=110+(int)column*226;
        uint32_t a=area(x1,y1,x1+218,y2,2,rows);
        if(!column)first=a;
        for(uint32_t row=0;row<rows;row++) {
            uint32_t index=page*per_page+column*rows+row;
            if(index>=n)break;
            uint32_t person=staff[index],name_args[]={person,scratch,128,1};
            call(0x53dba0u,0,4,name_args);
            if(rt_unwinding){free(staff);return UINT32_MAX;}
            char name[128];snprintf(name,sizeof name,"%s",win_str(scratch));
            if(own) {
                uint32_t pick_args[]={club,person,team};
                int selected;
                uint32_t id,data;
                if(view & 0x800u) {
                    uint32_t penalty[]={person,0};
                    selected=(int8_t)call(0x601880u,rd32(g_mem,0xb63c98u),2,penalty);
                    id=selected<0?0x24u:0x23u;data=person;
                } else {
                    selected=(int8_t)call(0x8972c0u,rd32(g_mem,0xde1d08u),3,pick_args);
                    id=selected<0?0xbu:0xau;data=selected<0?person:(uint32_t)selected;
                }
                char number[16];snprintf(number,sizeof number,selected<0?"-":"%d",selected+1);
                cell(a,0,row,number,id,data);
            }
            cell(a,1,row,name,0x7d7u,person);
            if(rt_unwinding){free(staff);return UINT32_MAX;}
        }
    }
    char summary[96];snprintf(summary,sizeof summary,"%u players - page %u/%u",n,page+1,pages);
    uint32_t foot=area(110,bottom-30,780,bottom-6,3,1);
    if(page)cell(foot,0,0,"Previous",PAGE_ID,page-1);
    cell(foot,1,0,summary,0,0);
    if(page+1<pages)cell(foot,2,0,"Next",PAGE_ID,page+1);
    free(staff);return first;
}
int squad_three_input(uint32_t at)
{
    if(!options_bool(OPT_THREE_COLUMN_SQUADS) || (uint16_t)rd32(g_mem,at)!=PAGE_ID)return 0;
    uint32_t p=win_press_count();if(p==press)return 2;press=p;
    uint32_t next=rd32(g_mem,at+0x40);if(next<pages)page=next;
    return 1;
}
