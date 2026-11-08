/* Original shortlist startup: constructor 0x839a80 builds position indexes at
 * 0x839cf8. Index builder 0x839e60 scans people for 16 categories, twice.
 * Predicate 0x844300 accepts no-player rows in category 15 via allocated
 * non-player data (+0x69), including tagged historical capacity unless filtered.
 * Both predicate returns pop two arguments (0x844482/0x8444f1). */
#include "startup_log.h"
#include "player_visibility.h"
#include "shortlist_work.h"
#include "season_change.h"
static unsigned preparing, minimal_initialization;
static uint32_t deferred, skipped_valuations;
static uint64_t checked, hidden, started;
int gold_shortlist_person_dormant(uint32_t person)
{
    int empty=g_mem[person+0x5f]==6 &&
        !rd32(g_mem,person+0x39) && !rd32(g_mem,person+0x61);
    if(empty)++skipped_valuations;
    return empty;
}
int shortlist_startup_active(void) { return preparing != 0; }
void o_00844300(void);
RT_WRAP(00844300, visible_shortlist_candidate)
{
    uint32_t person = rt_arg(0);
    int visible = !person || person_is_searchable(person);
    if (preparing) {
        ++checked; if (!visible) ++hidden;
        if (!(checked % 262144u)) {
            uint64_t now = startup_clock();
            fprintf(stderr, "recomp: shortlist index: %llu candidate checks, %llu hidden/reserved rejected, category=%u, elapsed %.3f seconds\n",
                (unsigned long long)checked, (unsigned long long)hidden, (unsigned)(uint8_t)rt_arg(1),
                now>=started ? (double)(now-started)/1000000.0 : 0.0);
        }
    }
    if (!visible) { rt_ret_stdcall(0, 2); return; }
    o_00844300();
}
void o_00839a80(void);
RT_WRAP(00839a80, shortlist_constructor_timing)
{
    shortlist_work_reset(cpu.ecx);
    if (!preparing) checked = hidden = 0;
    ++preparing;
    uint64_t previous = started;
    uint64_t phase_start = startup_begin("allocate shortlist slots and build candidate indexes");
    started = phase_start;
    o_00839a80();
    startup_end("allocate shortlist slots and build candidate indexes", phase_start);
    started = previous;
    --preparing;
}
void o_0083a1b0(void);
RT_WRAP(0083a1b0, initial_club_shortlist_timing)
{
    if (!preparing) checked = hidden = 0;
    ++preparing;
    uint64_t previous = started;
    uint64_t phase_start = startup_begin("initialize club shortlist structures and budgets");
    started = phase_start;
    int minimal = season_change_is_creating();
    if(minimal){++minimal_initialization;deferred=0;}
    skipped_valuations=0;
    o_0083a1b0();
    if(minimal){--minimal_initialization;fprintf(stderr,"recomp: shortlists: %u initial target searches deferred to bounded in-game turns, %u dormant valuations skipped\n",deferred,skipped_valuations);}
    startup_end("initialize club shortlist structures and budgets", phase_start);
    started = previous;
    --preparing;
}

/* The expensive search from the initial budget loop at 0x83bab7. Keep slot
 * roles/budgets/contract valuations, but leave a valid empty target (-1).
 * During play the same original search uses bounded local candidate windows. */
void o_0083f3a0(void);
RT_WRAP(0083f3a0, incremental_shortlist_target)
{
    if(minimal_initialization && rd32(g_mem,cpu.esp)==0x83babcu){
        uint32_t slot=rt_arg(0),club=rt_arg(1);
        if(slot && shortlist_work_defer(cpu.ecx,club)){
            wr32(g_mem,slot+0xf,UINT32_MAX);++deferred;
            rt_ret_stdcall(0,3);return;
        }
    }
    uint32_t slot=rt_arg(0),club=rt_arg(1);
    if(!shortlist_work_may_search(club) && shortlist_work_defer(cpu.ecx,club)){
        /* Retain any existing target while this club waits its Continue. */
        rt_ret_stdcall(0,3);return;
    }
    shortlist_work_search_begin();
    o_0083f3a0();
    if(!rt_unwinding)shortlist_work_search_end(club,slot);
}
