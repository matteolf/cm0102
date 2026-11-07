/* Bounded AI target searches. Original indexes stay intact: the instruction
 * patch changes only the candidate loop's LOCAL start/end, never shared arrays.
 * Missing target IDs in original 37-byte slots are the durable pending state;
 * load reconstructs the native queue from these slots, without a save-format change. */
#include "shortlist_work.h"
#include "startup_log.h"
#include "season.h"
#include "season_change.h"
#include <stdlib.h>
#define WINDOW 64u
#define TURN_CANDIDATES 2048u
#define CLUBS_PER_TURN 8u
static uint32_t manager, clubs_base, club_count;
static uint32_t *queue, *cursors;
static uint8_t *queued;
static uint32_t head, pending;
static uint64_t last_turn = UINT64_MAX, budget_turn = UINT64_MAX;
static uint32_t normal_left, worker_left;
static int processing, reconstruct;
typedef struct { uint32_t total,count,offset; int partial,sampling; } SearchWindow;
static SearchWindow window, saved_windows[32];
static unsigned window_depth;
static uint32_t retry;
static uint64_t turn_key(void)
{
    return ((uint64_t)rd16(g_mem,0xae2c92u)<<32) |
        ((uint64_t)rd16(g_mem,0xae2c90u)<<8) | g_mem[0xae2c88u];
}
static void budgets(void)
{
    uint64_t key=turn_key();
    if(key!=budget_turn){budget_turn=key;normal_left=worker_left=TURN_CANDIDATES/2;}
}
static int club_id(uint32_t club,uint32_t *id)
{
    if(!clubs_base || club<clubs_base || (club-clubs_base)%581u) return 0;
    *id=(club-clubs_base)/581u; return *id<club_count && rd32(g_mem,club)==*id;
}
void shortlist_work_reset(uint32_t owner)
{
    free(queue);free(cursors);free(queued);queue=cursors=NULL;queued=NULL;
    manager=owner;clubs_base=rd32(g_mem,0xae23b4u);club_count=rd32(g_mem,0xae235cu);
    head=pending=0;processing=0;reconstruct=1;last_turn=budget_turn=UINT64_MAX;
    window=(SearchWindow){0};window_depth=0;
    if(!owner || !clubs_base || !club_count || club_count>100000u){club_count=0;return;}
    queue=calloc(club_count,sizeof *queue);queued=calloc(club_count,1);
    cursors=calloc((size_t)club_count*32,sizeof *cursors);
    if(!queue||!queued||!cursors)rt_fatal("cannot allocate incremental shortlist work");
}
int shortlist_work_defer(uint32_t owner,uint32_t club)
{
    uint32_t id;
    if(owner!=manager || !club_id(club,&id) || !queue)return 0;
    if(!queued[id]){queue[(head+pending)%club_count]=id;queued[id]=1;++pending;}
    return 1;
}
void shortlist_work_retry(uint32_t club)
{
    if(processing)retry=1;
    (void)shortlist_work_defer(manager,club);
}
uint64_t gold_shortlist_window(uint32_t club,uint32_t category,uint32_t side,uint32_t total)
{
    uint32_t id;window.sampling=0;
    if((int32_t)total<=0)return (uint64_t)total<<32;
    if(category>=16 || side>=2 || !cursors || !club_id(club,&id))
        return (uint64_t)total<<32; /* preserve original bounds outside a known world */
    budgets();
    uint32_t *left=processing?&worker_left:&normal_left;
    uint32_t count=total<WINDOW?total:WINDOW;
    if(*left<count){window.partial=1;return 0;}
    uint32_t *cursor=cursors+id*32+category+side*16;
    window.total=total;window.count=count;window.offset=*cursor;window.sampling=1;
    ++*cursor; /* each sorted stratum advances independently through its rows */
    *left-=count;if(count<total)window.partial=1;
    return (uint64_t)count<<32;
}
uint32_t gold_shortlist_index(uint32_t index)
{
    if(!window.sampling || !window.count || index>=window.count)return index;
    uint32_t first=(uint64_t)index*window.total/window.count;
    uint32_t end=(uint64_t)(index+1)*window.total/window.count;
    return first+window.offset%(end-first);
}
void shortlist_work_search_begin(void)
{
    if(window_depth>=32)rt_fatal("nested shortlist search exceeds its context capacity");
    saved_windows[window_depth++]=window;window=(SearchWindow){0};
}
void shortlist_work_search_end(uint32_t club,uint32_t slot)
{
    if(window.partial && slot && rd32(g_mem,slot+0xf)==UINT32_MAX)shortlist_work_retry(club);
    if(window_depth)window=saved_windows[--window_depth];
}
static void restore_pending(void)
{
    reconstruct=0;
    uint32_t records=rd32(g_mem,manager+0xdcu);
    if(!records)return;
    for(uint32_t id=0;id<club_count;id++){
        uint32_t row=records+id*9u,slots=rd32(g_mem,row);
        if(!slots || g_mem[row+4]!=1)continue;
        for(unsigned j=0;j<40;j++){
            uint32_t slot=slots+j*37u;
            if(g_mem[slot]!=11 && rd32(g_mem,slot+0xf)==UINT32_MAX){
                (void)shortlist_work_defer(manager,clubs_base+id*581u);break;
            }
        }
    }
}
void shortlist_work_turn(void)
{
    if(!manager || !club_count || rt_unwinding || !season_game_on() || season_change_is_creating())return;
    uint64_t key=turn_key();if(key==last_turn)return;last_turn=key;
    if(reconstruct)restore_pending();budgets();
    uint32_t limit=pending;if(limit>CLUBS_PER_TURN)limit=CLUBS_PER_TURN;
    uint32_t done=0;uint64_t started=startup_clock();
    while(done<limit && worker_left && pending && !rt_unwinding){
        uint32_t id=queue[head],club=clubs_base+id*581u;
        processing=1;retry=0;
        Cpu saved=cpu;cpu.ecx=manager;
        (void)rt_callback(0x83a730u,1,&club); /* normal cleanup/assessment/budget update */
        processing=0;
        if(rt_unwinding)break;
        cpu=saved;head=(head+1)%club_count;--pending;queued[id]=0;
        if(retry)(void)shortlist_work_defer(manager,club);
        ++done;
        if(startup_clock()-started>=100000u)break; /* soft time budget between clubs */
    }
    if(done)fprintf(stderr,"recomp: incremental shortlists: %u clubs, %u candidate allowance used, %u clubs queued, %.3f seconds\n",
        done,TURN_CANDIDATES/2-worker_left,pending,(double)(startup_clock()-started)/1000000.0);
}
