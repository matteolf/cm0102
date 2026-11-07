/* Keep the original 160 searches at their original offsets. Extra searches
 * are appended in 16 banks of 117 and use the original archive serializer.
 * The fixed ten-search editor borrows its last slot while editing one extra
 * scout; all other searches retain ownership of their buffers and results. */
#include "win.h"
#include "scout_assignments.h"
#include <stdio.h>
#define SEARCH_SIZE 0x2b0u
#define BASE_SEARCHES 160u
#define EXTRA_PER_MANAGER 117u
#define ALL_SEARCHES (BASE_SEARCHES+16u*EXTRA_PER_MANAGER)
#define MAX_SCOUTS 124u
static uint32_t bank_manager,bank_index,bank_self;
static uint32_t invoke(uint32_t fn,uint32_t self,int n,const uint32_t *args)
{
    if(rt_unwinding)return 0;
    Cpu saved=cpu;cpu.ecx=self;uint32_t v=rt_callback(fn,n,args);
    if(!rt_unwinding)cpu=saved;
    return v;
}
static uint32_t manager_now(void)
{return rd32(g_mem,0xb74c26u+(uint32_t)(int32_t)(int16_t)rd16(g_mem,0xb77c7au)*0x300u);}
static int manager_index(uint32_t manager)
{
    if(!manager)manager=manager_now();
    if(!manager)return -1;
    uint32_t n=rd32(g_mem,0xae2364u);
    if(n<16 || rd32(g_mem,manager)>=n)return -1;
    int64_t i=(int64_t)rd32(g_mem,manager)-n+16;
    return i>=0 && i<16?(int)i:-1;
}
static uint32_t search_at(uint32_t self,uint32_t manager,unsigned index)
{
    int m=manager_index(manager);
    if(!self || m<0 || index>=127)return 0;
    uint32_t row=index<10?(unsigned)m*10+index:BASE_SEARCHES+(unsigned)m*EXTRA_PER_MANAGER+index-10;
    return row<rd32(g_mem,self+8)?rd32(g_mem,self)+row*SEARCH_SIZE:0;
}
uint32_t rt_scout_list_count(uint32_t manager)
{
    uint32_t self=rd32(g_mem,0xb74448u);
    return manager_index(manager)>=0 && self && rd32(g_mem,self+8)==ALL_SEARCHES?127:10;
}
static int expand(uint32_t self)
{
    uint32_t count=rd32(g_mem,self+8),old=rd32(g_mem,self);
    if(count==ALL_SEARCHES)return 1;
    if(count!=BASE_SEARCHES || !old)return 0;
    uint32_t raw=rt_alloc_zero(4+ALL_SEARCHES*SEARCH_SIZE),base=raw+4;
    wr32(g_mem,raw,ALL_SEARCHES);
    memcpy(g_mem+base,g_mem+old,BASE_SEARCHES*SEARCH_SIZE);
    unsigned constructed=0;
    for(unsigned m=0;m<16;m++)for(unsigned j=0;j<EXTRA_PER_MANAGER;j++) {
        uint32_t p=base+(BASE_SEARCHES+m*EXTRA_PER_MANAGER+j)*SEARCH_SIZE;
        invoke(0x7ae390u,p,0,NULL);
        if(rt_unwinding)goto failed;
        constructed++;
        uint32_t owner=rd32(g_mem,0xae23bcu)+(rd32(g_mem,0xae2364u)-16+m)*110u,slot=j+10,type=4;
        invoke(0x7ae570u,p,1,&owner);invoke(0x7ae640u,p,1,&slot);invoke(0x7ae6e0u,p,1,&type);
        if(rt_unwinding)goto failed;
        snprintf(win_str(p+0xb),100,"Scout %u",j+8);
    }
    wr32(g_mem,self,base);wr32(g_mem,self+8,ALL_SEARCHES);
    /* Move the existing objects: their dynamic buffers must not be destroyed. */
    rt_free(old-4);
    return 1;
failed:
    /* A callback unwind ends this game creation. Keep the old table valid;
     * do not acknowledge a half-initialized replacement to its destructor. */
    (void)constructed;
    return 0;
}
static unsigned members(uint32_t club,uint32_t out[MAX_SCOUTS])
{
    if(!club)return 0;
    uint32_t args[]={club,0,1},related=invoke(0x540a50u,0,3,args);
    if(rt_unwinding)return 0;
    uint32_t sides[]={club,related};unsigned n=0;
    for(unsigned side=0;side<2;side++){
        uint32_t c=sides[side];if(!c || (side && c==club))continue;
        uint32_t data=rt_club_scout_data(c,0),cap=rt_club_scout_capacity(c);
        for(uint32_t i=0;i<cap && n<MAX_SCOUTS;i++){
            uint32_t s=rd32(g_mem,data+i*4);
            if(!s || rd32(g_mem,s+0x39)!=c || g_mem[s+0x3d]!=9)continue;
            unsigned j=0;while(j<n && out[j]!=s)j++;
            if(j==n)out[n++]=s;
        }
    }
    return n;
}
static int sync(uint32_t self,uint32_t manager)
{
    if(!manager)manager=manager_now();
    if(manager_index(manager)<0)return 0;
    uint32_t scouts[MAX_SCOUTS],club=rd32(g_mem,manager+0x39);
    unsigned count=members(club,scouts);
    if(rt_unwinding)return 0;
    if(count>7 && !expand(self))return 0;
    unsigned lists=rd32(g_mem,self+8)==ALL_SEARCHES?127:10;
    for(unsigned i=3;i<lists && !rt_unwinding;i++) {
        uint32_t p=search_at(self,manager,i),s=invoke(0x7ae950u,p,0,NULL);
        unsigned j=0;while(j<count && scouts[j]!=s)j++;
        if(s && j==count){uint32_t none=0;invoke(0x7ae8a0u,p,1,&none);}
    }
    for(unsigned i=0;i<count && !rt_unwinding;i++) {
        uint32_t free_list=0;int found=0;
        for(unsigned j=3;j<lists && !rt_unwinding;j++) {
            uint32_t p=search_at(self,manager,j),s=invoke(0x7ae950u,p,0,NULL);
            if(s==scouts[i]){found=1;break;}
            if(!s && !free_list)free_list=p;
        }
        if(!found && free_list)invoke(0x7ae8a0u,free_list,1,&scouts[i]);
    }
    return !rt_unwinding;
}
void o_007f7270(void);
RT_WRAP(007f7270, expanded_scout_sync)
{
    uint32_t self=cpu.ecx,manager=rt_arg(0);
    /* Preserve the original path, including edit-session refresh, for seven. */
    uint32_t m=manager?manager:manager_now(),scouts[MAX_SCOUTS];
    if(m && rd32(g_mem,self+8)==BASE_SEARCHES && members(rd32(g_mem,m+0x39),scouts)<=7){o_007f7270();return;}
    if(rt_unwinding)return;
    int ok=sync(self,manager);
    if(rt_unwinding)return;
    int index=manager_index(manager);
    uint32_t edit=index>=0?rd32(g_mem,self+0xc+(unsigned)index*4):0;
    if(edit)invoke(0x8043c0u,edit,0,NULL);
    if(!rt_unwinding)rt_ret_stdcall(ok,1);
}
void o_007f6cd0(void);
RT_WRAP(007f6cd0, expanded_scout_search)
{
    unsigned index=rt_arg(0)&255u;uint32_t manager=rt_arg(1);
    if(!manager)manager=manager_now();
    if(index==9 && manager==bank_manager)index=bank_index;
    if(index<10){o_007f6cd0();return;}
    rt_ret_stdcall(search_at(cpu.ecx,manager,index),2);
}
void o_007f7bb0(void);
RT_WRAP(007f7bb0, expanded_scout_load)
{
    uint32_t self=cpu.ecx;
    bank_manager=bank_index=bank_self=0;
    o_007f7bb0();
    if(rt_unwinding || !cpu.eax || rd32(g_mem,self+8)!=ALL_SEARCHES)return;
    uint32_t base=rd32(g_mem,self);
    for(unsigned m=0;m<16;m++)for(unsigned i=0;i<EXTRA_PER_MANAGER;i++)
        g_mem[base+(BASE_SEARCHES+m*EXTRA_PER_MANAGER+i)*SEARCH_SIZE+4]=(uint8_t)(i+10);
}
void o_008131c0(void);
RT_WRAP(008131c0, expanded_scout_editor_close)
{
    o_008131c0();
    uint32_t p=bank_manager?search_at(bank_self,bank_manager,bank_index):0;
    if(p)g_mem[p+4]=(uint8_t)bank_index;
    bank_manager=bank_index=bank_self=0;
}
uint32_t scout_assignment_count(uint32_t club)
{uint32_t all[MAX_SCOUTS];return members(club,all);}
uint32_t scout_assignment_staff(uint32_t club,unsigned index)
{uint32_t all[MAX_SCOUTS];unsigned n=members(club,all);return index<n?all[index]:0;}
int scout_assignment_open(uint32_t club,unsigned index)
{
    uint32_t owner[]={club,0,1};
    if(!invoke(0x600c90u,0,3,owner) || rt_unwinding)return 0;
    uint32_t manager=manager_now(),self=rd32(g_mem,0xb74448u);
    if(!manager || rd32(g_mem,manager+0x39)!=club || !self)return 0;
    uint32_t person=scout_assignment_staff(club,index);
    if(!person || !sync(self,manager))return 0;
    unsigned lists=rt_scout_list_count(manager);
    for(unsigned i=3;i<lists && !rt_unwinding;i++) {
        uint32_t p=search_at(self,manager,i),s=invoke(0x7ae950u,p,0,NULL);
        if(s!=person)continue;
        uint32_t slot=i;
        if(i>=10){bank_manager=manager;bank_index=i;bank_self=self;slot=9;g_mem[p+4]=9;}
        invoke(0x808540u,0,1,&slot);
        if(rt_unwinding){if(i>=10)g_mem[p+4]=(uint8_t)i;bank_manager=bank_index=bank_self=0;return 0;}
        return 1;
    }
    return 0;
}
