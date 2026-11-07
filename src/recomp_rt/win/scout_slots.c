/* Scout vectors retain seven native cache entries; canonical staff links persist extras. */
#include "../rt.h"
#include "../rt_host.h"
#include <stdlib.h>
#include "options.h"

#define CLUB_TABLE 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATIONS 0xae2350u
#define STAFF_TABLE 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define CLUB_SIZE 0x245u
#define STAFF_SIZE 0x6eu
#define OFFSET 0x1b3u
#define CLASSIC 7u
#define MAX_SCOUTS 124u

typedef struct { uint32_t data, capacity; } Scouts;
static Scouts *clubs;
static uint32_t clubs_n, table_key, staff_key, count_key;
static unsigned frozen;
static uint32_t revision;
uint32_t rt_club_scout_revision(void) { return revision; }


static int row_of(uint32_t club, uint32_t *row)
{
    uint32_t table = rd32(g_mem, CLUB_TABLE), n = rd32(g_mem, CLUB_COUNT), nn = rd32(g_mem, NATIONS);
    if (!table || !club || club < table || (club - table) % CLUB_SIZE || (uint64_t)nn * 2 > n) return 0;
    uint32_t i = (club - table) / CLUB_SIZE;
    if (i >= n - 2 * nn || rd32(g_mem, club) != i) return 0;
    *row = i;
    return 1;
}

void rt_club_scout_reset(void)
{
    revision++;
    if (clubs) for (uint32_t i = 0; i < clubs_n; i++) if (clubs[i].data) rt_free(clubs[i].data);
    free(clubs);
    clubs = NULL;
    clubs_n = table_key = staff_key = count_key = 0;
}

void rt_club_scout_freeze(int entering)
{
    if (entering) frozen++;
    else if (frozen) frozen--;
}

static uint32_t grow(uint32_t club, Scouts *r)
{
    uint32_t old = r->data ? r->capacity : CLASSIC;
    if (old > UINT32_MAX / 8u) rt_fatal("club scoutes exceed guest address space");
    uint32_t capacity = r->data ? old * 2 : 16;
    if(capacity>MAX_SCOUTS)capacity=MAX_SCOUTS;
    if(capacity<=old)return r->data?r->data:club+OFFSET;
    uint32_t next = rt_alloc_zero(capacity * 4);
    memcpy(g_mem + next, g_mem + (r->data ? r->data : club + OFFSET), (size_t)old * 4);
    if (r->data) rt_free(r->data);
    r->data = next;
    r->capacity = capacity;
    return next;
}

static void sync_cache(uint32_t club, const Scouts *r)
{
    uint32_t at = 0;
    for (uint32_t i = 0; i < r->capacity && at < CLASSIC; i++) {
        uint32_t staff = rd32(g_mem, r->data + i * 4);
        if (staff) wr32(g_mem, club + OFFSET + at++ * 4, staff);
    }
    while (at < CLASSIC) wr32(g_mem, club + OFFSET + at++ * 4, 0);
}

static int prepare(void)
{
    uint32_t table = rd32(g_mem, CLUB_TABLE), staff = rd32(g_mem, STAFF_TABLE);
    uint32_t n = rd32(g_mem, CLUB_COUNT), nn = rd32(g_mem, NATIONS), count = rd32(g_mem, STAFF_COUNT);
    if (frozen || !table || !staff || (uint64_t)nn * 2 > n) return 0;
    n -= 2 * nn;
    if (clubs && clubs_n == n && table_key == table && staff_key == staff && count_key == count) return 1;
    rt_club_scout_reset();
    if (!n || (uint64_t)n * sizeof(Scouts) > SIZE_MAX ||
        (uint64_t)staff + (uint64_t)count * STAFF_SIZE > UINT64_C(0x100000000)) return 0;
    clubs = calloc(n, sizeof *clubs);
    if (!clubs) rt_fatal("cannot allocate club scout index");
    clubs_n = n;
    table_key = table;
    staff_key = staff;
    count_key = count;
    /* Import canonical staff links once per database generation, retaining the
     * order of the original cache. Extra members are reconstructed on reload. */
    for (uint32_t i = 0; i < count; i++) {
        uint32_t s = staff + i * STAFF_SIZE, club = rd32(g_mem, s + 0x39), row;
        uint8_t job = rd8(g_mem, s + 0x3d);
        if (job != 9 || rd32(g_mem, s) != i || !row_of(club, &row)) continue;
        Scouts *r = &clubs[row];
        uint32_t data = r->data ? r->data : club + OFFSET, cap = r->data ? r->capacity : CLASSIC;
        uint32_t empty = cap, j;
        for (j = 0; j < cap; j++) {
            uint32_t found = rd32(g_mem, data + j * 4);
            if (found == s) break;
            if (!found && empty == cap) empty = j;
        }
        if (j < cap) continue;
        if (empty == cap) {
            data = grow(club, r);
            if(r->capacity<=cap)continue; /* invalid input beyond the supported limit */
        }
        wr32(g_mem, data + empty * 4, s);
    }
    for (uint32_t i = 0; i < n; i++) if (clubs[i].data) sync_cache(table + i * CLUB_SIZE, &clubs[i]);
    return 1;
}

uint32_t rt_club_scout_data(uint32_t club, uint32_t need_free)
{
    uint32_t row;
    if (frozen || !row_of(club, &row) || !prepare()) return club + OFFSET;
    Scouts *r = &clubs[row];
    uint32_t data = r->data ? r->data : club + OFFSET, cap = r->data ? r->capacity : CLASSIC;
    if (need_free) {
        for (uint32_t i = 0; i < cap; i++) if (!rd32(g_mem, data + i * 4)) return data;
        data = grow(club, r);
    }
    return data;
}

uint32_t rt_club_scout_capacity(uint32_t club)
{
    uint32_t row;
    if (!frozen && clubs && row_of(club, &row) && row < clubs_n && clubs[row].data) return clubs[row].capacity;
    return CLASSIC;
}

void rt_club_scout_write(uint32_t club, uint32_t index, uint32_t staff)
{
    revision++;
    uint32_t row;
    if (!frozen && clubs && row_of(club, &row) && row < clubs_n && clubs[row].data) {
        Scouts *r = &clubs[row];
        if (index >= r->capacity) rt_fatal("club scout write outside allocated vector");
        wr32(g_mem, r->data + index * 4, staff);
        sync_cache(club, r);
    } else {
        if (index >= CLASSIC) rt_fatal("club scout write outside classic storage");
        wr32(g_mem, club + OFFSET + index * 4, staff);
    }
}

void rt_club_scout_remove(uint32_t club, uint32_t staff)
{
    uint32_t data = rt_club_scout_data(club, 0), cap = rt_club_scout_capacity(club);
    /* Clear all matches, as the original direct-removal loops do. */
    for (uint32_t i = 0; i < cap; i++)
        if (rd32(g_mem, data + i * 4) == staff) rt_club_scout_write(club, i, 0);
}

uint32_t rt_club_scout_count(uint32_t club)
{
    if (!club) return 0;
    uint32_t data = rt_club_scout_data(club, 0), cap = rt_club_scout_capacity(club), count = 0;
    for (uint32_t i = 0; i < cap; i++) count += rd32(g_mem, data + i * 4) != 0;
    return count;
}


uint32_t rt_club_scout_admission_capacity(uint32_t club)
{
    uint32_t n=rt_club_scout_capacity(club);
    return options_bool(OPT_EXPANDED_SCOUTS)?n:(n<7?n:7);
}
