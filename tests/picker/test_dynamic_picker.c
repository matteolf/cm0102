/* Exercise the actual picker, with synthetic guest records and callback results.
 * Including the implementation also lets the assignment test use the same
 * Hungarian solver that the public computation calls. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *test_malloc(size_t n);
static void *test_calloc(size_t n, size_t size);
static void test_free(void *p);
#define malloc test_malloc
#define calloc test_calloc
#define free test_free
#include "../../src/recomp_rt/win/picker.c"
#undef malloc
#undef calloc
int options_enum(OptionId id){(void)id;return 4;}
#undef free

Cpu cpu;
int rt_unwinding;
uint8_t *g_mem;
static size_t allocations, outstanding, fail_at = SIZE_MAX;

static void *test_malloc(size_t n)
{
    if (allocations++ == fail_at) return NULL;
    void *p = malloc(n);
    if (p) outstanding++;
    return p;
}
static void *test_calloc(size_t n, size_t size)
{
    if (allocations++ == fail_at) return NULL;
    void *p = calloc(n, size);
    if (p) outstanding++;
    return p;
}
static void test_free(void *p)
{
    if (p) { assert(outstanding); outstanding--; }
    free(p);
}

enum { MEMORY_SIZE = 0xe10000, CLUB_AT = 0x1000, STAFF_AT = 0x10000, DATA_AT = 0x100000,
       STAFF_ROW = 0x6e, DATA_ROW = 0x40, MAX_TEST_PLAYERS = 5000 };
static size_t players;
static int runtime_dynamic;
static int mixed_squads;
static uint32_t injured = UINT32_MAX;
static unsigned store_calls;
static uint32_t unwind_fn;
static uint32_t selection_marker;

uint32_t rt_alloc_zero(uint32_t size) { (void)size; abort(); }
void rt_free(uint32_t p) { (void)p; abort(); }
void o_0062c680(void) { abort(); }
int playersearch_holds_update(uint32_t staff) { (void)staff; return 0; }
void rt_fatal(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    abort();
}

uint32_t rt_callback(uint32_t fn, int argc, const uint32_t *args)
{
    (void)argc;
    if(fn==unwind_fn){rt_unwinding=1;cpu.esp=0x777;cpu.eax=0xabc;return 0;}
    switch (fn) {
    case 0x4cc130: return mixed_squads?(rd32(g_mem,args[0])&1?2:1):2;
    case 0x5fbd00: return 0x3000;
    case 0x62c400: return rd32(g_mem, args[0]) == injured ? 2 : 0;
    case 0x7757d0: return 0;
    case 0x62c590: return 100;
    case 0x543280: return 1;
    case 0x5431e0: return rd32(g_mem, args[0]) + 20 >= players ? 20 : 2;
    case 0x45cbe0: return 1;
    case 0x896fe0: case 0x896a90: case 0x897760:
        store_calls++;
        selection_marker = 0;
        return 1;
    case 0x6e1cf0: return 20;
    default: fprintf(stderr, "unexpected picker callback %#x\n", fn); abort();
    }
}

static size_t dynamic_roster(uint32_t club, uint32_t *out, size_t room)
{
    assert(club == CLUB_AT);
    for (size_t i = 0; out && i < players && i < room; i++) out[i] = STAFF_AT + (uint32_t)i * STAFF_ROW;
    return players;
}

/* Runtime test double: the production picker must consult this source without
 * requiring a startup registration call. Its compatibility mode mimics the
 * legacy fallback; the extended mode supplies every staff record. */
size_t rt_club_roster_list(uint32_t club, uint32_t *out, size_t room)
{
    if (runtime_dynamic) return dynamic_roster(club, out, room);
    for (size_t i = 0; out && i < 50 && i < room; i++)
        out[i] = rd32(g_mem, club + SQUAD + 4 * (uint32_t)i);
    return 50;
}

static size_t unstable_roster(uint32_t club, uint32_t *out, size_t room)
{
    dynamic_roster(club, out, room);
    return players + (out != NULL);
}

static size_t oversized_roster(uint32_t club, uint32_t *out, size_t room)
{
    (void)club; (void)out; (void)room;
    return SIZE_MAX;
}

static void fixture(size_t count)
{
    players = count;
    injured = UINT32_MAX;
    memset(g_mem, 0, MEMORY_SIZE);
    wr32(g_mem, STAFF_COUNT, (uint32_t)count);
    for (size_t i = 0; i < count; i++) {
        uint32_t staff = STAFF_AT + (uint32_t)i * STAFF_ROW, data = DATA_AT + (uint32_t)i * DATA_ROW;
        wr32(g_mem, staff, (uint32_t)i);
        wr32(g_mem, staff + PLAYER_DATA, data);
        wr16(g_mem, staff + AGE, i + 20 >= count ? 20 : 29);
        wr16(g_mem, data + ABILITY, 100);
        for (uint32_t j = 0x0f; j <= 0x19; j++) g_mem[data + j] = 15;
        if (i < 50) wr32(g_mem, CLUB_AT + SQUAD + 4 * (uint32_t)i, staff);
    }
    picker_set_roster_source(dynamic_roster);
}

static const uint16_t formation[SLOTS] = {1, 0x104, 0x104, 0x804, 0x84, 0x110, 0x110, 0x810, 0x90, 0x140, 0x140};

static void large_and_empty(void)
{
    const size_t counts[] = {0, 1, 50, 51, 256, MAX_TEST_PLAYERS};
    for (size_t j = 0; j < sizeof counts / sizeof *counts; j++) {
        fixture(counts[j]);
        for (int kind = 1; kind <= 3; kind++) {
            Pick p;
            int got = picker_compute_view(CLUB_AT, 1, kind, formation, 0, &p);
            assert(got == (players < 16 ? (int)players : 16));
            assert(p.bench == (players > SLOTS ? (int)players - SLOTS : 0));
            for (int s = 0; s < p.slots; s++) {
                if (!p.staff[s]) continue;
                uint32_t id = rd32(g_mem, p.staff[s]);
                assert(id < players);
                if (players > 50) assert(id + 20 >= players); /* best players live beyond original slots */
                for (int q = 0; q < s; q++) assert(p.staff[q] != p.staff[s]);
            }
            int rows[SLOTS];
            for (int s = 0; s < SLOTS; s++) rows[s] = s;
            Depth d;
            assert(picker_depth(CLUB_AT, 1, formation, 0, &p, rows, SLOTS, &d) == (int)players);
            if (players > 50)
                for (int s = 0; s < SLOTS; s++) {
                    assert(d.n[s] == 3);
                    for (int k = 0; k < d.n[s]; k++) assert(rd32(g_mem, d.staff[s][k]) + 20 >= players);
                }
            picker_destroy(&p);
            assert(!p.bench_staff && !p.bench && !p.slots && !outstanding);
        }
    }
    /* The runtime's compatibility mode still sees the original fifty slots. */
    picker_set_roster_source(NULL);
    Pick p;
    assert(picker_compute_view(CLUB_AT, 1, 1, formation, 0, &p) == 16);
    assert(p.bench == 39);
    for (int s = 0; s < p.slots; s++) assert(rd32(g_mem, p.staff[s]) < 50);
    picker_destroy(&p);
    assert(!outstanding);
    runtime_dynamic = 1;
    assert(picker_compute_view(CLUB_AT, 1, 1, formation, 0, &p) == 16);
    assert(p.bench == MAX_TEST_PLAYERS - SLOTS);
    for (int s = 0; s < p.slots; s++) assert(rd32(g_mem, p.staff[s]) >= MAX_TEST_PLAYERS - 20);
    picker_destroy(&p);
    runtime_dynamic = 0;
}

static void failures(void)
{
    fixture(256);
    Pick p;
    allocations = 0;
    assert(picker_compute_view(CLUB_AT, 1, 1, formation, 0, &p) == 16);
    size_t total = allocations;
    picker_destroy(&p);
    wr32(g_mem, CLUB_AT + MANAGER, 0x2000);
    for (int s = 0; s < SLOTS; s++) wr16(g_mem, 0x3000 + 0x12d + (uint32_t)s * 2, formation[s]);
    for (size_t fail = 0; fail < total; fail++) {
        allocations = 0;
        fail_at = fail;
        assert(picker_compute_view(CLUB_AT, 1, 1, formation, 0, &p) == 0);
        assert(!p.slots && !p.bench && !p.bench_staff && !outstanding);
        picker_destroy(&p);
        allocations = 0;
        selection_marker = 0xfeedbeefu;
        store_calls = 0;
        assert(picker_pick(CLUB_AT, 1, 1) == 0);
        assert(!store_calls && selection_marker == 0xfeedbeefu && !outstanding);
    }
    fail_at = SIZE_MAX;
    picker_set_roster_source(unstable_roster);
    assert(!picker_compute_view(CLUB_AT, 1, 1, formation, 0, &p) && !outstanding);
    picker_set_roster_source(oversized_roster);
    assert(!picker_compute_view(CLUB_AT, 1, 1, formation, 0, &p) && !outstanding);
}

static size_t three_candidates(uint32_t club,uint32_t *out,size_t room)
{
    (void)club;for(size_t i=0;out && i<3 && i<room;i++)out[i]=STAFF_AT+(uint32_t)i*STAFF_ROW;return 3;
}
static void scoped_source_and_unwind(void)
{
    fixture(80);Pick p;
    assert(picker_compute_from(CLUB_AT,1,1,formation,0,three_candidates,&p)==3);picker_destroy(&p);
    assert(picker_compute_view(CLUB_AT,1,1,formation,0,&p)==16);picker_destroy(&p);
    unwind_fn=0x5431e0;
    assert(picker_compute_from(CLUB_AT,1,1,formation,0,three_candidates,&p)==0);
    assert(rt_unwinding && cpu.esp==0x777 && cpu.eax==0xabc && !outstanding);
    picker_destroy(&p);rt_unwinding=0;unwind_fn=0;
    assert(picker_compute_view(CLUB_AT,1,1,formation,0,&p)==16);picker_destroy(&p);
}

static long long brute(const long long *w, int rows, int cols, int row, unsigned used)
{
    if (row == rows) return 0;
    long long best = LLONG_MIN;
    for (int c = 0; c < cols; c++) {
        if (used & (1u << c)) continue;
        long long value = w[row * cols + c] + brute(w, rows, cols, row + 1, used | (1u << c));
        if (value > best) best = value;
    }
    return best;
}

static void assignment(void)
{
    uint32_t seed = 10102;
    for (int rows = 1; rows <= 4; rows++)
        for (int cols = rows; cols <= 6; cols++)
            for (int trial = 0; trial < 40; trial++) {
                long long w[24];
                for (int i = 0; i < rows * cols; i++) {
                    seed = seed * 1664525u + 1013904223u;
                    w[i] = (int)((seed >> 16) % 41) - 20;
                }
                int picked[4];
                assert(hungarian(rows, cols, w, picked));
                long long score = 0;
                for (int r = 0; r < rows; r++) {
                    assert(picked[r] >= 0 && picked[r] < cols);
                    for (int q = 0; q < r; q++) assert(picked[r] != picked[q]);
                    score += w[r * cols + picked[r]];
                }
                assert(score == brute(w, rows, cols, 0, 0));
                assert(!outstanding);
            }
}

static void foot_and_lane(void)
{
    Candidate c[2] = {{.staff=1,.data=0x2000},{.staff=2,.data=0x2100}};
    for(int i=0;i<2;i++){
        memset(g_mem+c[i].data+0x0f,20,11);
        memset(c[i].attr,15,sizeof c[i].attr);
    }
    wr8(g_mem,c[0].data+0x3b,20);wr8(g_mem,c[0].data+0x30,1);
    wr8(g_mem,c[1].data+0x3b,1);wr8(g_mem,c[1].data+0x30,20);
    int first[]={1,1},taken[2],team[2];
    /* Same printed role on both sides; test every outfield role and wings. */
    for(unsigned role=2;role<=0x40;role<<=1){
        for(int wide=0;wide<2;wide++){
            uint16_t masks[]={(uint16_t)(role|(wide?0x800:0x400)),(uint16_t)(role|(wide?0x80:0x100))};
            memset(taken,0,sizeof taken);
            assert(assign(c,2,first,masks,0,2,taken,team));
            assert(team[0]==1&&team[1]==0);
        }
    }
    assert(value(&c[0],0x104)>value(&c[0],0x404));
    assert(value(&c[0],0x204)==value(&c[1],0x204));
    assert(foot_percent(&c[0],1)==100&&foot_percent(&c[0],4)==100);
    /* A genuinely weak alternative must not win solely through its foot. */
    memset(c[1].attr,4,sizeof c[1].attr);
    uint16_t right[]={0x404};memset(taken,0,sizeof taken);
    assert(assign(c,2,first,right,0,1,taken,team)&&team[0]==0);
    /* Sparse roster: wrong-footed player still fills a needed position. */
    memset(taken,0,sizeof taken);
    assert(assign(c,1,first,right,0,1,taken,team)&&team[0]==0);
    wr8(g_mem,c[0].data+0x30,20);
    assert(foot_percent(&c[0],0x104)==100&&foot_percent(&c[0],0x404)==100);
    wr8(g_mem,c[0].data+0x30,0);
    assert(foot_percent(&c[0],0x404)==100);
    memset(c[0].attr,0,sizeof c[0].attr);
    assert(value(&c[0],0x404)==PICK_UNSCORED);
    assert(!outstanding);
}

static void lines_and_exclusions(void)
{
    Candidate c[7]={0};int first[7],taken[7]={0},team[7];uint16_t masks[7];
    /* Reverse pitch order: slot order and printed text must not define a line. */
    for(unsigned r=0;r<7;r++){
        c[r].staff=0x70000+r*110;c[r].data=0x80000+r*0x100;
        memset(c[r].attr,15,sizeof c[r].attr);memset(g_mem+c[r].data+0xf,1,11);
        wr8(g_mem,c[r].data+0xf+r,20);memset(g_mem+c[r].data+0x17,20,3);
        first[r]=1;masks[6-r]=(uint16_t)((1u<<r)|(r?0x200:0));
    }
    assert(assign(c,7,first,masks,0,7,taken,team));
    for(unsigned i=0;i<7;i++)assert(team[i]==(int)(6-i));
    uint32_t staff=c[2].staff,d=c[2].data;wr32(g_mem,staff,0);wr32(g_mem,staff+0x61,d);wr32(g_mem,0xae2364,1);wr32(g_mem,0xae23bc,staff);
    wr8(g_mem,d+0x13,20);wr8(g_mem,d+0x16,20);
    assert(role_editor_remove(staff,2,4));
    assert(value(c+2,0x804)==-1); /* Removed D(R), including WB fallback. */
    assert(value(c+2,0x810)>0&&value(c+2,0x104)>0);
    role_editor_reset();
}

static void isolated_squads(void)
{
 fixture(40);mixed_squads=1;club_teams_reset();
 assert(club_team_move(rd32(g_mem,CLUB_AT),2,CLUB_U18,17));
 wr16(g_mem,STAFF_AT+2*STAFF_ROW+AGE,17);
 Candidate *c=NULL;int n=load(CLUB_AT,0,0,CLUB_FIRST,&c,NULL);assert(n==19);
 for(int i=0;i<n;i++)assert(!(rd32(g_mem,c[i].staff)&1)&&rd32(g_mem,c[i].staff)!=2);test_free(c);
 Pick p;for(int kind=1;kind<=3;kind++){
  assert(picker_compute_view(CLUB_AT,1,kind,formation,0,&p)==16);
  for(int i=0;i<p.slots;i++)if(p.staff[i])assert(rd32(g_mem,p.staff[i])&1);
  for(int i=0;i<p.bench;i++)assert(rd32(g_mem,p.bench_staff[i])&1);picker_destroy(&p);
 }
 n=load(CLUB_AT,0,0,CLUB_U18,&c,NULL);assert(n==1&&rd32(g_mem,c[0].staff)==2);test_free(c);
 /* A short reserve roster stays short instead of borrowing from seniors. */
 fixture(1);mixed_squads=1;assert(picker_compute_view(CLUB_AT,1,1,formation,0,&p)==0);picker_destroy(&p);
 selection_marker=123;unsigned before=store_calls;assert(!picker_pick_formation(CLUB_AT,1,1,formation)&&store_calls==before+2&&!selection_marker);
 mixed_squads=0;club_teams_reset();assert(!outstanding);
}

int main(void)
{
    g_mem = calloc(1, MEMORY_SIZE);
    assert(g_mem);
    assignment();
    lines_and_exclusions();
    foot_and_lane();
    large_and_empty();
    isolated_squads();
    failures();
    scoped_source_and_unwind();
    free(g_mem);
    puts("dynamic picker: 5000 candidates, depth, legacy source, allocation failures and exact assignment passed");
    return 0;
}
