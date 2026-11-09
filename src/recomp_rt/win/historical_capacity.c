#include "historical_capacity.h"
#include "../rt.h"

static uint32_t extra;
int historical_capacity_prepare(uint32_t count)
{
    if (count > 400000u) return 0;
    extra = count;
    rt_historical_spare = 1325u + count;
    return 1;
}
uint32_t historical_capacity_extra(void) { return extra; }
void historical_capacity_tag(void)
{
    rt_historical_kept=0;
    uint32_t staff=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);
    if(!staff||n<16)return;
    /* Extra NPCs consume the high end of the reserve. Keep our low-end rows. */
    uint32_t tagged=0;
    for(uint32_t i=0;i<n-16&&tagged<extra;i++){
        uint32_t s=staff+i*110;
        if(g_mem[s+0x5f]==6&&!rd32(g_mem,s+0x39)&&!rd32(g_mem,s+0x61)){
            g_mem[s+0x6d]=0xbd;tagged++;
        }
    }
}
uint32_t historical_capacity_detach_unused(void)
{
    uint32_t staff=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u),changed=0;
    if(!staff || (uint64_t)staff+(uint64_t)n*110>UINT32_MAX)return 0;
    for(uint32_t i=0;i<n;i++){
        uint32_t s=staff+i*110;
        if(rd32(g_mem,s)==i && g_mem[s+0x5f]==6 && g_mem[s+0x6d]==0xbd &&
           !rd32(g_mem,s+0x39) && !rd32(g_mem,s+0x61) && rd32(g_mem,s+0x69)){
            wr32(g_mem,s+0x69,0);changed++;
        }
    }
    return changed;
}

/* These are reserved future identities, not unemployed people. A materialized
 * historical player clears the marker at historical_intake.c:insert_player. */
int rt_historical_slot_unused(uint32_t s)
{
    uint32_t base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);
    if(!base || s<base || (s-base)%110u || (s-base)/110u>=n)return 0;
    /* Older saves do not retain the marker. Their canonical empty rows also
     * have no name, common name or job. Never infer this for a named person. */
    int reserved=g_mem[s+0x6d]==0xbd || (!rd32(g_mem,s+4) && !rd32(g_mem,s+8) &&
        !rd32(g_mem,s+12) && !g_mem[s+0x3d]);
    return rd32(g_mem,s)==(s-base)/110u && g_mem[s+0x5f]==6 && reserved &&
           !rd32(g_mem,s+0x39) && !rd32(g_mem,s+0x61) && !rd32(g_mem,s+0x69);
}

/* Repair old queues without retiring/recycling their reserved identities.
 * The original retirement list is a contiguous array of 26-byte records. */
uint32_t historical_retirements_prune(uint32_t manager)
{
    if(!manager)return 0;
    uint32_t data=rd32(g_mem,manager+4),n=rd32(g_mem,manager+8),cap=rd32(g_mem,manager+12);
    uint32_t staff=rd32(g_mem,0xae23bcu),sn=rd32(g_mem,0xae2364u),out=0;
    if(!data || !staff || n>cap || (uint64_t)data+(uint64_t)n*26>UINT32_MAX ||
       (uint64_t)staff+(uint64_t)sn*110>UINT32_MAX)return 0;
    for(uint32_t i=0;i<n;i++){
        uint32_t row=data+i*26,id=rd32(g_mem,row);
        if(id<sn && rt_historical_slot_unused(staff+id*110))continue;
        if(out!=i)memmove(g_mem+data+out*26,g_mem+row,26);
        out++;
    }
    if(out!=n)wr32(g_mem,manager+8,out);
    return n-out;
}
