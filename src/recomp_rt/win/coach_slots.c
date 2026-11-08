/* Extended club coach membership. Club +0x19f remains a five-entry cache;
 * staff +0x39 / job +0x3d persist the complete set (jobs 8 and 15).
 * National teams keep their original five slots. Allocation never changes cpu.
 * The player's roster lifecycle also freezes/resets these vectors, because
 * save_database temporarily replaces staff club pointers with file IDs. */
#include "../rt.h"
#include "../rt_host.h"
#include <stdlib.h>

#define CLUB_TABLE 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATIONS 0xae2350u
#define STAFF_TABLE 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define CLUB_SIZE 0x245u
#define STAFF_SIZE 0x6eu
#define OFFSET 0x19fu
#define CLASSIC 5u

typedef struct { uint32_t data, capacity; } Coaches;
static Coaches *clubs;
static uint32_t clubs_n, table_key, staff_key, count_key;
static unsigned frozen;
static uint32_t revision;
uint32_t rt_club_coach_revision(void) { return revision; }
static uint32_t staff_screen_data, staff_screen_capacity;

static int row_of(uint32_t club, uint32_t *row)
{
    uint32_t table = rd32(g_mem, CLUB_TABLE), n = rd32(g_mem, CLUB_COUNT), nn = rd32(g_mem, NATIONS);
    if (!table || !club || club < table || (club - table) % CLUB_SIZE || (uint64_t)nn * 2 > n) return 0;
    uint32_t i = (club - table) / CLUB_SIZE;
    if (i >= n - 2 * nn || rd32(g_mem, club) != i) return 0;
    *row = i;
    return 1;
}

void rt_club_coach_reset(void)
{
    rt_club_scout_reset();
    revision++;
    if (clubs) for (uint32_t i = 0; i < clubs_n; i++) if (clubs[i].data) rt_free(clubs[i].data);
    free(clubs);
    if (staff_screen_data) rt_free(staff_screen_data);
    staff_screen_data = staff_screen_capacity = 0;
    clubs = NULL;
    clubs_n = table_key = staff_key = count_key = 0;
}

void rt_club_coach_freeze(int entering)
{
    rt_club_scout_freeze(entering);
    if (entering) frozen++;
    else if (frozen) frozen--;
}

static uint32_t grow(uint32_t club, Coaches *r)
{
    uint32_t old = r->data ? r->capacity : CLASSIC;
    if (old > UINT32_MAX / 8u) rt_fatal("club coaches exceed guest address space");
    uint32_t capacity = r->data ? old * 2 : 16;
    uint32_t next = rt_alloc_zero(capacity * 4);
    memcpy(g_mem + next, g_mem + (r->data ? r->data : club + OFFSET), (size_t)old * 4);
    if (r->data) rt_free(r->data);
    r->data = next;
    r->capacity = capacity;
    return next;
}

static void sync_cache(uint32_t club, const Coaches *r)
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
    rt_club_coach_reset();
    if (!n || (uint64_t)n * sizeof(Coaches) > SIZE_MAX ||
        (uint64_t)staff + (uint64_t)count * STAFF_SIZE > UINT64_C(0x100000000)) return 0;
    clubs = calloc(n, sizeof *clubs);
    if (!clubs) rt_fatal("cannot allocate club coach index");
    clubs_n = n;
    table_key = table;
    staff_key = staff;
    count_key = count;
    /* Import canonical staff links once per database generation, retaining the
     * order of the original cache. Extra members are reconstructed on reload. */
    for (uint32_t i = 0; i < count; i++) {
        uint32_t s = staff + i * STAFF_SIZE, club = rd32(g_mem, s + 0x39), row;
        uint8_t job = rd8(g_mem, s + 0x3d);
        if ((job != 8 && job != 15) || rd32(g_mem, s) != i || !row_of(club, &row)) continue;
        Coaches *r = &clubs[row];
        uint32_t data = r->data ? r->data : club + OFFSET, cap = r->data ? r->capacity : CLASSIC;
        uint32_t empty = cap, j;
        for (j = 0; j < cap; j++) {
            uint32_t found = rd32(g_mem, data + j * 4);
            if (found == s) break;
            if (!found && empty == cap) empty = j;
        }
        if (j < cap) continue;
        if (empty == cap) data = grow(club, r);
        wr32(g_mem, data + empty * 4, s);
    }
    for (uint32_t i = 0; i < n; i++) if (clubs[i].data) sync_cache(table + i * CLUB_SIZE, &clubs[i]);
    return 1;
}

uint32_t rt_club_coach_data(uint32_t club, uint32_t need_free)
{
    uint32_t row;
    if (frozen || !row_of(club, &row) || !prepare()) return club + OFFSET;
    Coaches *r = &clubs[row];
    uint32_t data = r->data ? r->data : club + OFFSET, cap = r->data ? r->capacity : CLASSIC;
    if (need_free) {
        for (uint32_t i = 0; i < cap; i++) if (!rd32(g_mem, data + i * 4)) return data;
        data = grow(club, r);
    }
    return data;
}

uint32_t rt_club_coach_capacity(uint32_t club)
{
    uint32_t row;
    if (!frozen && clubs && row_of(club, &row) && row < clubs_n && clubs[row].data) return clubs[row].capacity;
    return CLASSIC;
}

void rt_club_coach_write(uint32_t club, uint32_t index, uint32_t staff)
{
    revision++;
    uint32_t row;
    if (!frozen && clubs && row_of(club, &row) && row < clubs_n && clubs[row].data) {
        Coaches *r = &clubs[row];
        if (index >= r->capacity) rt_fatal("club coach write outside allocated vector");
        wr32(g_mem, r->data + index * 4, staff);
        sync_cache(club, r);
    } else {
        if (index >= CLASSIC) rt_fatal("club coach write outside classic storage");
        wr32(g_mem, club + OFFSET + index * 4, staff);
    }
}

void rt_club_coach_remove(uint32_t club, uint32_t staff)
{
    uint32_t data = rt_club_coach_data(club, 0), cap = rt_club_coach_capacity(club);
    /* Clear all matches, as the original direct-removal loops do. */
    for (uint32_t i = 0; i < cap; i++)
        if (rd32(g_mem, data + i * 4) == staff) rt_club_coach_write(club, i, 0);
}

uint32_t rt_club_coach_count(uint32_t club)
{
    if (!club) return 0;
    uint32_t data = rt_club_coach_data(club, 0), cap = rt_club_coach_capacity(club), count = 0;
    for (uint32_t i = 0; i < cap; i++) count += rd32(g_mem, data + i * 4) != 0;
    return count;
}

/* Full staff list for the original club Staff screen. The other bounded
 * callers of 0x544c70 retain their original caller-owned scratch buffers. */

static uint32_t list_club(uint32_t club, uint32_t out, uint32_t room, uint32_t count)
{
    if (!club) return count;
    const uint32_t data = rt_club_coach_data(club, 0), cap = rt_club_coach_capacity(club);
    static const uint32_t fixed[] = {0xbf, 0xc3, 0xc7, 0xcb, 0xcf, 0xd3};
    for (unsigned i = 0; i < sizeof fixed / sizeof *fixed; i++) {
        uint32_t staff = rd32(g_mem, club + fixed[i]);
        if (!staff) continue;
        if (out && count < room) wr32(g_mem, out + 4 * count, staff);
        count++;
    }
    for (uint32_t i = 0; i < cap; i++) {
        uint32_t staff = rd32(g_mem, data + 4 * i);
        if (!staff) continue;
        if (out && count < room) wr32(g_mem, out + 4 * count, staff);
        count++;
    }
    uint32_t scouts=rt_club_scout_data(club,0), scout_cap=rt_club_scout_capacity(club);
    for(uint32_t i=0;i<scout_cap;i++) {
        uint32_t staff=rd32(g_mem,scouts+i*4);if(!staff)continue;
        if(out && count<room)wr32(g_mem,out+count*4,staff);
        count++;
    }
    for(uint32_t i=0;i<3;i++) {
        uint32_t staff=rd32(g_mem,club+0x1cf+i*4);if(!staff)continue;
        if(out && count<room)wr32(g_mem,out+count*4,staff);
        count++;
    }
    return count;
}

uint32_t rt_club_staff_list(uint32_t club, uint32_t related, uint32_t out, uint32_t room)
{
    uint32_t count = list_club(club, out, room, 0);
    return list_club(related == club ? 0 : related, out, room, count);
}

uint32_t rt_club_staff_screen_build(uint32_t club)
{
    /* The checked call replacement synchronises cpu first. rt_callback owns
     * its temporary guest stack and propagates the game's unwind unchanged. */
    Cpu saved = cpu;
    const uint32_t args[] = {club, 0, 1};
    uint32_t related = rt_callback(0x540a50u, 3, args);
    if (rt_unwinding) return 0;
    cpu = saved;
    uint32_t count = rt_club_staff_list(club, related, 0, 0);
    if (count > 32765u) rt_fatal("staff list exceeds the original signed-word renderer");
    if (count > staff_screen_capacity) {
        uint32_t next = rt_alloc_zero(count * 4);
        if (staff_screen_data) rt_free(staff_screen_data);
        staff_screen_data = next;
        staff_screen_capacity = count;
    }
    if (count) rt_club_staff_list(club, related, staff_screen_data, count);
    return count;
}

uint32_t rt_club_staff_screen_data(void) { return staff_screen_data; }
