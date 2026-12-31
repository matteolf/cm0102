/* Club squad list builder 0x4841d0 for rosters above 50 players.
 *
 * The original has a 50-pointer stack array and a signed byte count. Its
 * filters and comparator dispatch are reproduced here with a guest heap
 * vector and a uint32_t count; comparators and list operations remain the
 * original functions. For <=50 members and explicit 50-slot input arrays,
 * the original translation runs unchanged.
 *
 * Inspected original: 0x4841d0..0x48497c. See the research note supplied with
 * this change. The linked list still has a signed 16-bit count; an output
 * exceeding INT16_MAX returns an explicit failure rather than wrapping it.
 */
#include "../rt.h"
#include "../rt_host.h"
#include "club_teams.h"
#include "player_visibility.h"

#include <limits.h>
#include <stdio.h>

/* Provided by roster_slots.c; data includes holes and classic virtual rows. */
uint32_t rt_club_roster_data(uint32_t club, uint32_t need_free);
uint32_t rt_club_roster_capacity(uint32_t club);
uint32_t rt_club_roster_count(uint32_t club);

void o_004841d0(void);

typedef struct {
    uint32_t club, team, sort, a3, a4, a5, a6, filter, list, match, fixture,
             prefix, source, variant;
} Args;

static uint32_t cc(uint32_t fn, int n, const uint32_t *a)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, a);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t tc(uint32_t fn, uint32_t self, int n, const uint32_t *a)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, a);
    if (!rt_unwinding) cpu = saved;
    return r;
}

/* -1: original call unwound, 0: filtered out, 1: included. The order is the
 * order of 0x484249..0x484547; calls can perform daily player updates. */
static int include(const Args *a, uint32_t staff, uint32_t paired)
{
    uint32_t pd = staff ? rd32(g_mem, staff + 0x61) : 0;
    if (!pd || !player_is_visible(staff)) return 0;
    uint32_t f = a->filter, r, one[1] = {a->club};
    r = cc(0x53b900u, 1, one);
    if (rt_unwinding) return -1;
    if (r) {
        uint32_t q[3] = {staff, rd32(g_mem, a->club + 0x53), 1};
        r = cc(0x53d980u, 3, q);
        if (rt_unwinding) return -1;
        if (r) {
            uint32_t leave[5] = {a->club, staff, 0, 1, 0};
            cc(0x53c190u, 5, leave);
            if (rt_unwinding) return -1;
        }
    }
    r = cc(0x53b900u, 1, one);
    if (rt_unwinding) return -1;
    if (!r) {
        uint32_t q[3] = {a->club, 0, 1};
        r = cc(0x600c90u, 3, q);
        if (rt_unwinding) return -1;
        if (!r && (int32_t)rd32(g_mem, staff) >= (int32_t)rd32(g_mem, 0xae2364u) &&
            (g_mem[staff + 0x5e] & 2)) return 0;
    }
    if (!((f & 1) && (f & 0x20))) {
        uint32_t q[1] = {pd};
        r = cc(0x5b7d20u, 1, q);
        if (rt_unwinding) return -1;
        static const uint32_t flags[] = {2, 4, 8, 0x10, 0x40, 0x80, 0x100};
        static const uint32_t positions[] = {1, 6, 0x38, 0x40, 0x80, 0x200, 0x800};
        for (unsigned i = 0; i < sizeof flags / sizeof *flags; i++)
            if ((f & flags[i]) && !(r & positions[i])) return 0;
    }
    if (!(f & 0x400)) {
        int selected = 0;
        uint32_t q[3] = {a->club, 0, 1};
        r = cc(0x600c90u, 3, q);
        if (rt_unwinding) return -1;
        if (r) {
            uint32_t sel[3] = {a->club, staff, a->team};
            r = tc(0x8972c0u, rd32(g_mem, 0xde1d08u), 3, sel);
            if (rt_unwinding) return -1;
            selected = (int8_t)r > -1;
        } else if (a->match) {
            /* Match side records are 1573 bytes apart; 20 stored IDs, each
             * fixture player record 73 bytes (0x48438a..0x4843db). */
            uint32_t side = a->match + (rd32(g_mem, a->club) != rd32(g_mem, a->match) ? 1573u : 0);
            for (uint32_t i = 0; i < 20; i++)
                if (rd32(g_mem, side + 0x190 + 73 * i) == rd32(g_mem, staff)) { selected = 1; break; }
        }
        r = cc(0x53b900u, 1, one);
        if (rt_unwinding) return -1;
        if (r && (g_mem[staff + 0x5e] & (a->team ? 4 : 8)) && !selected) return 0;
        if (f & 0x200) {
            r = cc(0x53b900u, 1, one);
            if (rt_unwinding) return -1;
            if (!r) {
                r = cc(0x600c90u, 3, q);
                if (rt_unwinding) return -1;
                if (r) {
                    uint32_t contract[2] = {staff, a->club};
                    r = tc(0x4cc130u, rd32(g_mem, 0xae1050u), 2, contract);
                    if (rt_unwinding) return -1;
                    if ((uint8_t)r == (a->team ? 1 : 2) && !selected) return 0;
                }
            }
        }
    }
    if (!(f & 0x800)) {
        uint32_t q[4] = {staff, a->fixture, a->club, 0xae2c90u};
        r = cc(0x45cbe0u, 4, q);
        if (rt_unwinding) return -1;
        if ((f & 0x1000) && !r) return 0;
        if ((f & 0x2000) && r) return 0;
    }
    if (!(f & 0x4000) && (f & 0x8000) && g_mem[staff + 0x6d] != 2 &&
        (int8_t)g_mem[staff + 0x18] > 19) {
        if (rd32(g_mem, a->club + 0x1db) != UINT32_MAX) return 0;
        if (paired && rd32(g_mem, paired + 0x1db) != UINT32_MAX) return 0;
    }
    if (!(f & 0x10000) && (f & 0x20000) &&
        (int32_t)rd32(g_mem, staff) >= (int32_t)rd32(g_mem, 0xae2364u)) return 0;
    if (!(f & 0x40000) && (f & 0x80000) && g_mem[staff + 0x6d] == 8) return 0;
    if (!(f & 0x100000) && (f & 0x200000)) {
        if (rd32(g_mem, staff + 0x39) != a->club) {
            uint32_t q[3] = {a->club, 0, 1};
            r = cc(0x540a50u, 3, q);
            if (rt_unwinding) return -1;
            if (rd32(g_mem, staff + 0x39) != r) return 0;
        }
        uint32_t q[1] = {staff};
        r = tc(0x4cf5a0u, rd32(g_mem, 0xae1050u), 1, q);
        if (rt_unwinding) return -1;
        if (!r) return 0;
        r = tc(0x4cf5a0u, rd32(g_mem, 0xae1050u), 1, q);
        if (rt_unwinding) return -1;
        if ((g_mem[r + 0x35] & 0x3f) == 5) return 0;
    }
    return 1;
}

/* The first matching sort bit wins, exactly as 0x484624..0x484865. */
static uint32_t comparator(const Args *a)
{
    uint32_t f = a->sort;
    if (f & 1) return a->variant ? 0x485630u : 0x485470u;
    if (f & 2) return 0x4856a0u;
    if (f & 4) return 0x4857a0u;
    if (f & 8) return 0x485830u;
    if (f & 0x10) {
        uint32_t q[1] = {a->club};
        return tc(0x775790u, rd32(g_mem, 0xb74318u), 1, q) ? 0x485960u : 0x485a60u;
    }
    static const uint32_t flags1[] = {0x20,0x40,0x80,0x100,0x200,0x8000000,0x4000000,0x400,0x800,0x1000};
    static const uint32_t cmp1[] = {0x485ba0,0x485ed0,0x485fd0,0x4860e0,0x4863c0,0x4861e0,0x4862c0,0x4864e0,0x486620,0x486760};
    for (unsigned i = 0; i < sizeof flags1 / sizeof *flags1; i++)
        if (f & flags1[i]) return cmp1[i];
    if (f & 0x2000) {
        uint32_t q[1] = {a->club};
        return tc(0x775790u, rd32(g_mem, 0xb74318u), 1, q) ? 0x485960u : 0x486760u;
    }
    static const uint32_t flags2[] = {0x4000,0x8000,0x10000,0x20000,0x40000,0x20000000,0x80000,0x10000000,0x100000,0x200000,0x400000,0x800000,0x2000000};
    static const uint32_t cmp2[] = {0x4868c0,0x486970,0x486a30,0x486af0,0x486c70,0x486e60,0x486f80,0x487030,0x487140,0x487250,0x487360,0x487470,0x485d20};
    for (unsigned i = 0; i < sizeof flags2 / sizeof *flags2; i++)
        if (f & flags2[i]) return cmp2[i];
    return 0;
}

RT_WRAP(004841d0, dynamic_club_squad_list)
{
    Args a = {rt_arg(0), rt_arg(1), rt_arg(2), rt_arg(3), rt_arg(4), rt_arg(5), rt_arg(6),
              rt_arg(7), rt_arg(8), rt_arg(9), rt_arg(10), rt_arg(11), rt_arg(12), rt_arg(13)};
    if (!a.club || !a.list) { o_004841d0(); return; }
    uint32_t data = a.source ? a.source : rt_club_roster_data(a.club, 0);
    uint32_t capacity = a.source ? 50 : rt_club_roster_capacity(a.club);
    unsigned category=club_team_context(rd32(g_mem,a.club));
    int hidden = 0;
    for (uint32_t i = 0; data && i < capacity; i++) {
        uint32_t staff = rd32(g_mem, data + i * 4);
        if (staff && (!player_is_visible(staff)||player_academy_locked(staff))) { hidden = 1; break; }
    }
    if (!hidden && !category && (a.source ||
        (rt_club_roster_count(a.club) <= 50 && !club_team_has_assignments(rd32(g_mem,a.club)) && !club_team_context(rd32(g_mem,a.club))))) {
        o_004841d0();
        return;
    }
    uint32_t first[3] = {a.club, 0, 1};
    uint32_t paired = cc(0x540a50u, 3, first);
    if (rt_unwinding) return;
    tc(0x68d080u, a.list, 0, NULL);
    if (rt_unwinding) return;
    uint32_t one[1] = {a.club};
    tc(0x90d4f0u, rd32(g_mem, 0xde2f70u), 1, one);
    if (rt_unwinding) return;

    if(!category)category=a.team?CLUB_RESERVES:CLUB_FIRST;
    if (!data || capacity > (UINT32_MAX - 4) / 4) rt_fatal("roster screen: invalid vector size");
    uint32_t vector = rt_alloc((capacity + 1) * 4), count = 0;
    for (uint32_t i = 0; i < capacity; i++) {
        uint32_t staff = rd32(g_mem, data + i * 4);
        if(staff&&category<CLUB_U20&&player_academy_locked(staff))continue;
        int member = staff && (!a.source || category>=CLUB_U20) ? player_squad_matches(a.club,staff,category) : -1;
        if((!a.source || category>=CLUB_U20) && (member==0 || (category>=CLUB_U20 && member!=1)))continue;
        Args filters=a;
        /* An explicit extended assignment replaces the old binary squad test;
         * all unrelated status/position/availability filters still execute. */
        if(member==1)filters.filter|=0x400u;
        int keep = include(&filters, staff, paired);
        if (keep < 0) { rt_free(vector); return; }
        if (keep) wr32(g_mem, vector + 4 * count++, staff);
    }
    if (count > INT16_MAX) {
        fprintf(stderr, "recomp: squad screen cannot represent %u rows in its 16-bit list\n", count);
        rt_free(vector);
        rt_ret_cdecl(0);
        return;
    }
    if (count) {
        uint32_t scratch = vector + capacity * 4;
        wr32(g_mem, scratch, 0);
        uint32_t q[3] = {a.club, scratch, 1};
        wr32(g_mem, 0xad9db0u, a.club);
        uint32_t other = cc(0x540a50u, 3, q);
        if (rt_unwinding) { rt_free(vector); return; }
        wr32(g_mem, 0xadab3cu, !rd32(g_mem, scratch) && other ? other : a.club);
        wr8(g_mem, 0xadab4au, a.a4);
        wr8(g_mem, 0xadab33u, a.a3);
        wr32(g_mem, 0xadab38u, a.match);
        wr8(g_mem, 0xad9db4u, a.a6);
        wr32(g_mem, 0xadab34u, a.team);
        wr8(g_mem, 0xad9db5u, a.a5);
        wr32(g_mem, 0xadab44u, a.fixture);
        uint32_t slot = (uint32_t)(int32_t)(int16_t)rd16(g_mem, 0xb77c7au);
        wr32(g_mem, 0xadadf0u, rd32(g_mem, 0xb74c26u + slot * 0x300));
        uint32_t cmp = comparator(&a);
        if (rt_unwinding) { rt_free(vector); return; }
        if (cmp) {
            uint32_t sort[4] = {vector, count, 4, cmp};
            cc(0x945333u, 4, sort);
            if (rt_unwinding) { rt_free(vector); return; }
        }
        if (a.prefix) {
            uint32_t sort[4] = {vector, count < a.prefix ? count : a.prefix, 4, 0x4857a0u};
            cc(0x945333u, 4, sort);
            if (rt_unwinding) { rt_free(vector); return; }
        }
        for (uint32_t i = 0; i < count; i++) {
            uint32_t at = a.sort & 0x1000000u ? count - i - 1 : i;
            uint32_t append[2] = {vector + 4 * at, 4};
            tc(0x68d0d0u, a.list, 2, append);
            if (rt_unwinding) { rt_free(vector); return; }
        }
    }
    rt_free(vector);
    rt_ret_cdecl(1);
}
