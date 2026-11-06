/* Dynamic playing-club slot vectors. The first 50 game slots remain a cache
 * for legacy readers and club.dat; staff/contract links persist full membership.
 * National teams keep the original storage. Helpers never call game code or
 * alter the emulated CPU, including while allocating guest heap blocks. */
#include "roster_slots.h"
#include "../rt.h"
#include "../rt_host.h"
#include "../roster_rebuild.h"

#include <stdlib.h>
#include <string.h>

#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATIONS 0xae2350u
#define STAFF 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define CLUB_SIZE 0x245u
#define SQUAD 0xd7u
#define CLASSIC 50u

typedef struct { uint32_t data, cap; } Slots;
typedef struct { uint32_t *staff, count, cap; } Pending;
static Slots *clubs;
static uint32_t clubs_n, table_key, staff_key, staff_count_key;
static unsigned frozen;
static int creating;

typedef struct {uint32_t club,allowed[CLASSIC];} MatchView;
static MatchView match_views[2];static int match_view_on;
static MatchView *match_view(uint32_t club)
{if(!match_view_on)return NULL;for(unsigned i=0;i<2;i++)if(match_views[i].club==club)return match_views+i;return NULL;}
static int match_allowed(const MatchView *v,uint32_t staff)
{if(!staff)return 1;for(unsigned i=0;i<CLASSIC;i++)if(v->allowed[i]==staff)return 1;return 0;}
int rt_club_roster_match_begin(uint32_t home,uint32_t away)
{
 if(match_view_on || frozen || !home || !away || home==away)return 0;
 match_views[0].club=home;match_views[1].club=away;
 for(unsigned side=0;side<2;side++)for(unsigned i=0;i<CLASSIC;i++)match_views[side].allowed[i]=rd32(g_mem,match_views[side].club+SQUAD+i*4);
 match_view_on=1;return 1;
}
void rt_club_roster_match_end(void){match_view_on=0;memset(match_views,0,sizeof match_views);}

static int row_of(uint32_t club, uint32_t *row)
{
    uint32_t table = rd32(g_mem, CLUBS), n = rd32(g_mem, CLUB_COUNT), nn = rd32(g_mem, NATIONS);
    if (!club || !table || (uint64_t)nn * 2 > n || club < table || (club - table) % CLUB_SIZE) return 0;
    uint32_t i = (club - table) / CLUB_SIZE;
    if (i >= n - 2 * nn || rd32(g_mem, club) != i) return 0;
    *row = i;
    return 1;
}

void rt_club_roster_reset(void)
{
    rt_club_roster_match_end();
    rt_club_coach_reset();
    if (clubs) for (uint32_t i = 0; i < clubs_n; i++) if (clubs[i].data) rt_free(clubs[i].data);
    free(clubs);
    clubs = NULL;
    clubs_n = table_key = staff_key = staff_count_key = 0;
}

void rt_club_roster_freeze(int entering)
{
    rt_club_coach_freeze(entering);
    if (entering) frozen++;
    else if (frozen) frozen--;
}

void rt_club_roster_creating(int entering)
{
    int next = entering != 0;
    if (creating == next) return;
    rt_club_roster_reset();
    creating = next;
}

typedef struct { Pending *rows; uint32_t count; } Collect;
static int collect(uint32_t club, uint32_t staff, void *opaque)
{
    Collect *c = opaque;
    if (club >= c->count) return 1;
    Pending *r = &c->rows[club];
    if (r->count == r->cap) {
        if (r->cap >= UINT32_MAX / 8) return 1;
        uint32_t cap = r->cap ? r->cap * 2 : 64;
        uint32_t *p = realloc(r->staff, (size_t)cap * sizeof *p);
        if (!p) return 1;
        r->staff = p;
        r->cap = cap;
    }
    r->staff[r->count++] = staff;
    return 0;
}

static uint32_t capacity_for(uint32_t count)
{
    uint32_t cap = 64;
    while (cap <= count) {
        if (cap > UINT32_MAX / 8) rt_fatal("club roster exceeds guest address space");
        cap *= 2;
    }
    return cap;
}

static void sync_cache(uint32_t club, const Slots *r)
{
    uint32_t at = 0;
    for (uint32_t i = 0; i < r->cap && at < CLASSIC; i++) {
        uint32_t s = rd32(g_mem, r->data + i * 4);
        if (s) wr32(g_mem, club + SQUAD + at++ * 4, s);
    }
    while (at < CLASSIC) wr32(g_mem, club + SQUAD + at++ * 4, 0);
}

static int prepare(void)
{
    uint32_t table = rd32(g_mem, CLUBS), st = rd32(g_mem, STAFF), ns = rd32(g_mem, STAFF_COUNT);
    uint32_t nc = rd32(g_mem, CLUB_COUNT), nn = rd32(g_mem, NATIONS);
    if (frozen || !table || !st || (uint64_t)nn * 2 > nc) return 0;
    nc -= 2 * nn;
    if (clubs && clubs_n == nc && table_key == table && staff_key == st && staff_count_key == ns) return 1;
    rt_club_roster_reset();
    if (!nc || (uint64_t)nc * sizeof(Pending) > SIZE_MAX) return 0;
    Collect c = {calloc(nc, sizeof(Pending)), nc};
    Slots *next = calloc(nc, sizeof *next);
    if (!c.rows || !next) { free(c.rows); free(next); return 0; }
    RosterRebuildResult result = creating
        ? roster_rebuild_during_creation(g_mem, UINT64_C(0x100000000), collect, &c)
        : roster_rebuild(g_mem, UINT64_C(0x100000000), collect, &c);
    if (result == ROSTER_REBUILD_OK) {
        for (uint32_t i = 0; i < nc; i++) {
            Pending *p = &c.rows[i];
            if (p->count <= CLASSIC) continue;
            next[i].cap = capacity_for(p->count);
            next[i].data = rt_alloc_zero(next[i].cap * 4);
            memcpy(g_mem + next[i].data, p->staff, (size_t)p->count * 4);
        }
        clubs = next;
        clubs_n = nc;
        table_key = table;
        staff_key = st;
        staff_count_key = ns;
    } else free(next);
    for (uint32_t i = 0; i < nc; i++) free(c.rows[i].staff);
    free(c.rows);
    return result == ROSTER_REBUILD_OK;
}

uint32_t rt_club_roster_data(uint32_t club, uint32_t need_free)
{
    if(match_view(club))return club+SQUAD;
    uint32_t row;
    if (frozen || !row_of(club, &row) || !prepare()) return club + SQUAD;
    Slots *r = &clubs[row];
    if (!r->data) {
        if (!need_free) return club + SQUAD;
        for (uint32_t i = 0; i < CLASSIC; i++) if (!rd32(g_mem, club + SQUAD + i * 4)) return club + SQUAD;
        r->cap = 128;
        r->data = rt_alloc_zero(r->cap * 4);
        memcpy(g_mem + r->data, g_mem + club + SQUAD, CLASSIC * 4);
    } else if (need_free) {
        for (uint32_t i = 0; i < r->cap; i++) if (!rd32(g_mem, r->data + i * 4)) return r->data;
        uint32_t cap = capacity_for(r->cap);
        uint32_t data = rt_alloc_zero(cap * 4);
        memcpy(g_mem + data, g_mem + r->data, (size_t)r->cap * 4);
        rt_free(r->data);
        r->data = data;
        r->cap = cap;
    }
    return r->data;
}

uint32_t rt_club_roster_capacity(uint32_t club)
{
    if(match_view(club))return CLASSIC;
    uint32_t row;
    /* Never realloc here: callers may hold a pointer into the vector. */
    if (!frozen && clubs && row_of(club, &row) && row < clubs_n && clubs[row].data) return clubs[row].cap;
    return CLASSIC;
}

void rt_club_roster_write(uint32_t club, uint32_t slot, uint32_t staff)
{
    MatchView *v=match_view(club);
    if(v){if(slot>=CLASSIC)rt_fatal("match roster write outside working cache");if(match_allowed(v,staff))wr32(g_mem,club+SQUAD+slot*4,staff);return;}
    uint32_t row;
    if (!frozen && clubs && row_of(club, &row) && row < clubs_n && clubs[row].data) {
        Slots *r = &clubs[row];
        if (slot >= r->cap) rt_fatal("club roster write outside allocated vector");
        wr32(g_mem, r->data + slot * 4, staff);
        sync_cache(club, r);
        return;
    }
    if (slot >= CLASSIC) rt_fatal("club roster write outside classic storage");
    wr32(g_mem, club + SQUAD + slot * 4, staff);
}

size_t rt_club_roster_list(uint32_t club, uint32_t *out, size_t room)
{
    if (!club) return 0;
    uint32_t data = rt_club_roster_data(club, 0), cap = rt_club_roster_capacity(club);
    size_t count = 0;
    for (uint32_t i = 0; i < cap; i++) {
        uint32_t staff = rd32(g_mem, data + i * 4);
        if (!staff) continue;
        if (out && count < room) out[count] = staff;
        count++;
    }
    return count;
}

uint32_t rt_club_roster_count(uint32_t club)
{
    return (uint32_t)rt_club_roster_list(club, NULL, 0);
}

/* A selected player must be in the legacy match-side working set as well.
 * Move him to the front, retaining all other members and the order of earlier
 * selections. Repeated selections put at most the twenty chosen players ahead
 * of the other members; subsequent cache writes preserve those positions. */
void rt_club_roster_promote(uint32_t club, uint32_t staff)
{
    MatchView *view=match_view(club);
    if(view){
        if(!staff || !match_allowed(view,staff))return;
        for(unsigned i=0;i<CLASSIC;i++)if(rd32(g_mem,club+SQUAD+i*4)==staff){memmove(g_mem+club+SQUAD+4,g_mem+club+SQUAD,i*4);wr32(g_mem,club+SQUAD,staff);return;}
        return;
    }
    uint32_t row;
    if (!staff || frozen || !row_of(club, &row)) return;
    (void)rt_club_roster_data(club, 0);
    if (!clubs || row >= clubs_n || !clubs[row].data) return;
    Slots *r = &clubs[row];
    for (uint32_t i = 0; i < r->cap; i++) {
        if (rd32(g_mem, r->data + 4 * i) != staff) continue;
        memmove(g_mem + r->data + 4, g_mem + r->data, (size_t)i * 4);
        wr32(g_mem, r->data, staff);
        sync_cache(club, r);
        return;
    }
}
