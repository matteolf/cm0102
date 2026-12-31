/* The training editor originally embedded 50 five-byte player/group rows at
 * its start; schedules begin immediately at +0xfa. Keep that layout intact
 * and move only the player rows to a separate vector. Canonical assignments
 * remain in the original training manager's per-player table and save data.
 * Original code inspected: 0x8b3410, 0x8b0b40, 0x8b0dc0, 0x8b5000. */
#include "../rt.h"
#include "../rt_host.h"
#include "club_teams.h"
#include "player_visibility.h"
#include <stdlib.h>

typedef struct PlayerRows {
    struct PlayerRows *next;
    uint32_t object, data, count;
} PlayerRows;
static PlayerRows *editors;

static PlayerRows *find(uint32_t object)
{
    for (PlayerRows *p = editors; p; p = p->next) if (p->object == object) return p;
    return NULL;
}

static void forget(uint32_t object)
{
    PlayerRows **at = &editors;
    while (*at) {
        PlayerRows *p = *at;
        if (p->object != object) { at = &p->next; continue; }
        *at = p->next;
        rt_free(p->data);
        free(p);
        return;
    }
}

void rt_training_players_reset(void)
{
    while (editors) forget(editors->object);
}

uint32_t rt_training_players_data(uint32_t object)
{
    PlayerRows *p = find(object);
    return p ? p->data : object;
}

uint32_t rt_training_players_count(uint32_t object)
{
    PlayerRows *p = find(object);
    return p ? p->count : 50;
}

static uint32_t collect(uint32_t club, uint32_t related, uint32_t out)
{
    uint32_t count = 0, ns = rd32(g_mem, 0xae2364u);
    uint32_t owners[2] = {club, related == club ? 0 : related};
    for (unsigned side = 0; side < 2; side++) {
        if (!owners[side]) continue;
        uint32_t data = rt_club_roster_data(owners[side], 0), cap = rt_club_roster_capacity(owners[side]);
        for (uint32_t i = 0; i < cap; i++) {
            uint32_t s = rd32(g_mem, data + 4 * i);
            if (!s || rd32(g_mem, s) >= ns || !rd32(g_mem, s + 0x61)) continue;
            /* Parent-club loan membership must not train a player who is
             * actually away. The borrower's active +39 link is authoritative. */
            uint32_t active = rd32(g_mem, s + 0x39);
            if (active != owners[side]) continue;
            unsigned team=club_team_context(rd32(g_mem,club));
            if(!team&&player_academy_locked(s))continue;
            if(team && (owners[side]!=club || !player_is_visible(s) ||
               player_squad_matches(club,s,team)!=1))continue;
            if (out) wr32(g_mem, out + count * 5, s);
            count++;
        }
    }
    return count;
}

/* Called with resolved database links after the original first-50 import. */
void rt_training_players_import(uint32_t object, uint32_t manager, uint32_t club, uint32_t related)
{
    forget(object);
    uint32_t count = collect(club, related, 0);
    if (count <= 50 && !club_team_context(rd32(g_mem,club))) return;
    if (count > 32765u) rt_fatal("training list exceeds the original signed-word renderer");
    PlayerRows *p = calloc(1, sizeof *p);
    if (!p) rt_fatal("cannot allocate training editor rows");
    p->object = object;
    p->count = count;
    p->data = rt_alloc_zero(count ? count * 5 : 1);
    collect(club, related, p->data);
    uint32_t assignments = rd32(g_mem, manager + 0x651d);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t s = rd32(g_mem, p->data + 5 * i), player = rd32(g_mem, s + 0x61);
        uint32_t id = rd32(g_mem, player);
        wr8(g_mem, p->data + 5 * i + 4, rd8(g_mem, assignments + id * 6));
    }
    p->next = editors;
    editors = p;
}

void o_008b3410(void);
RT_WRAP(008b3410, extended_training_import)
{
    uint32_t manager = cpu.ecx, club = rt_arg(0), object = rt_arg(1);
    o_008b3410();
    if (rt_unwinding || !club || !object) return;
    Cpu saved = cpu;
    uint32_t args[] = {club, 0, 1};
    uint32_t related = rt_callback(0x540a50u, 3, args);
    if (rt_unwinding) return;
    cpu = saved;
    rt_training_players_import(object, manager, club, related);
}

RT_REPLACE(008b0dc0, extended_training_assign_player)
{
    uint32_t object = cpu.ecx, staff = rt_arg(0), group = rt_arg(1);
    uint32_t data = rt_training_players_data(object), count = rt_training_players_count(object);
    for (uint32_t i = 0; i < count; i++) if (rd32(g_mem, data + 5 * i) == staff) {
        wr8(g_mem, data + 5 * i + 4, (uint8_t)group);
        wr32(g_mem, object + 0x802, 1);
        break;
    }
    /* The original has no defined result; preserve eax and callee-saved regs. */
    cpu.esp += 12;
}

void o_008b9740(void);
RT_WRAP(008b9740, extended_training_editor_destroy)
{
    forget(cpu.ecx);
    o_008b9740();
}
