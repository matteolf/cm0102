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
