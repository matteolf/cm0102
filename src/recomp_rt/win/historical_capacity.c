#include "player_import.h"
#include "historical_capacity.h"
#include "../rt.h"
#include <stdlib.h>

static uint32_t extra;
int historical_capacity_prepare(uint32_t count)
{
    if (count > PLAYER_IMPORT_MAX_PLAYERS) return 0;
    extra = count;
    rt_historical_spare = 1325u + count;
    return 1;
}
uint32_t historical_capacity_extra(void) { return extra; }
static int empty_identity_name(uint32_t p,unsigned table)
{
 static const uint32_t bases[]={0xae23f0u,0xae23f4u,0xae23f8u},counts[]={0xae2398u,0xae239cu,0xae23a0u};
 if(!p||p==0xfffffffeu)return 1;
 uint32_t base=rd32(g_mem,bases[table]),n=rd32(g_mem,counts[table]);
 return base&&p>=base&&(p-base)%60u==0&&(p-base)/60u<n&&!g_mem[p];
}
void historical_capacity_tag(void)
{
    rt_historical_kept=0;
    uint32_t staff=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);
    if(!staff||n<16)return;
    /* Extra NPCs consume the high end of the reserve. Keep our low-end rows. */
    uint32_t tagged=0;
    for(uint32_t i=0;i<n-16&&tagged<extra;i++){
        uint32_t s=staff+i*110;
        if(g_mem[s+0x5f]==6&&!rd32(g_mem,s+0x39)&&!rd32(g_mem,s+0x61)&&
           empty_identity_name(rd32(g_mem,s+4),0)&&empty_identity_name(rd32(g_mem,s+8),1)&&empty_identity_name(rd32(g_mem,s+12),2)){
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

/* Original 0x7a5852..0x7a586c searches the entire retirement queue for every
 * eligible person. During this scan 0x7a8510 only appends (it can relocate the
 * allocation); sorting happens after the scan at 0x7a58d5. Keep the FIRST row
 * for each canonical ID, incrementally indexing appended records. The index
 * exists for one synchronous scan only and never changes guest data or RNG. */
static uint32_t *retirement_rows;
static uint32_t retirement_manager,retirement_staff_count,retirement_indexed;
void historical_retirement_index_end(void)
{
    free(retirement_rows);retirement_rows=NULL;
    retirement_manager=retirement_staff_count=retirement_indexed=0;
}
void historical_retirement_index_begin(uint32_t manager)
{
    historical_retirement_index_end();
    uint32_t n=rd32(g_mem,0xae2364u);
    if(!manager || !n || n>2000000u)return;
    retirement_rows=malloc((size_t)n*sizeof *retirement_rows);
    if(!retirement_rows)return;
    memset(retirement_rows,0xff,(size_t)n*sizeof *retirement_rows);
    retirement_manager=manager;retirement_staff_count=n;
}
int32_t historical_retirement_index_find(uint32_t manager,uint32_t id)
{
    if(!retirement_rows || manager!=retirement_manager ||
       rd32(g_mem,0xae2364u)!=retirement_staff_count || id>=retirement_staff_count)return -1;
    uint32_t n=rd32(g_mem,manager+8),data=rd32(g_mem,manager+4),cap=rd32(g_mem,manager+12);
    if(n<retirement_indexed || n>cap || n>INT32_MAX || (!data&&n) ||
       (uint64_t)data+(uint64_t)n*26>UINT32_MAX){
        historical_retirement_index_end();return -1;
    }
    for(;retirement_indexed<n;retirement_indexed++){
        uint32_t member=rd32(g_mem,data+retirement_indexed*26);
        if(member<retirement_staff_count && retirement_rows[member]==UINT32_MAX)
            retirement_rows[member]=retirement_indexed;
    }
    return retirement_rows[id]==UINT32_MAX?(int32_t)n:(int32_t)retirement_rows[id];
}
