#include "roster_rebuild.h"

#include <stddef.h>
#include <stdlib.h>

#define STAFF_COUNT 0xae2364u
#define STAFF_TABLE 0xae23bcu
#define CLUB_COUNT 0xae235cu
#define CLUB_TABLE 0xae23b4u
#define NATION_COUNT 0xae2350u
#define STAFF_ROWS 0xae2d0cu
#define CONTRACT_MANAGER 0xae1050u
#define STAFF_SIZE 0x6eu
#define CLUB_SIZE 0x245u
#define STAFF_ROW_SIZE 79u
#define CONTRACT_SIZE 80u

typedef struct { uint32_t club, staff; } Pair;
typedef struct {
    Pair *pairs;
    size_t count, capacity;
    uint64_t *keys;
    size_t key_capacity;
} Pairs;

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static int span(uint64_t size, uint32_t start, uint64_t bytes)
{
    return start && start < size && bytes <= size - start && bytes <= UINT64_C(0x100000000) - start;
}

static size_t bucket(uint64_t key, size_t capacity)
{
    key ^= key >> 30;
    key *= UINT64_C(0xbf58476d1ce4e5b9);
    key ^= key >> 27;
    key *= UINT64_C(0x94d049bb133111eb);
    key ^= key >> 31;
    return (size_t)key & (capacity - 1);
}

static int rehash(Pairs *p)
{
    if (p->key_capacity > SIZE_MAX / 2 / sizeof *p->keys) return 0;
    size_t capacity = p->key_capacity ? p->key_capacity * 2 : 256;
    uint64_t *keys = calloc(capacity, sizeof *keys);
    if (!keys) return 0;
    for (size_t i = 0; i < p->key_capacity; i++) {
        uint64_t key = p->keys[i];
        if (!key) continue;
        size_t j = bucket(key, capacity);
        while (keys[j]) j = (j + 1) & (capacity - 1);
        keys[j] = key;
    }
    free(p->keys);
    p->keys = keys;
    p->key_capacity = capacity;
    return 1;
}

static int add(Pairs *p, uint32_t club, uint32_t staff)
{
    uint64_t key = (uint64_t)club << 32 | staff; /* staff is never zero, so key zero is free */
    if (!p->key_capacity || p->count >= p->key_capacity / 2)
        if (!rehash(p)) return 0;
    size_t k = bucket(key, p->key_capacity);
    while (p->keys[k]) {
        if (p->keys[k] == key) return 1;
        k = (k + 1) & (p->key_capacity - 1);
    }
    if (p->count == p->capacity) {
        if (p->capacity > SIZE_MAX / 2 / sizeof *p->pairs) return 0;
        size_t capacity = p->capacity ? p->capacity * 2 : 256;
        Pair *pairs = realloc(p->pairs, capacity * sizeof *pairs);
        if (!pairs) return 0;
        p->pairs = pairs;
        p->capacity = capacity;
    }
    p->pairs[p->count++] = (Pair){club, staff};
    p->keys[k] = key;
    return 1;
}

static int club_id(const uint8_t *m, uint32_t pointer, uint32_t table, uint32_t count, uint32_t *id)
{
    if (pointer < table || (pointer - table) % CLUB_SIZE) return 0;
    *id = (pointer - table) / CLUB_SIZE;
    return *id < count && get32(m + pointer) == *id;
}

static RosterRebuildResult rebuild(const uint8_t *m, uint64_t size,
                                  RosterRebuildEmit emit, void *context, int creating)
{
    if (!m || !emit || !span(size, STAFF_ROWS, 4)) return ROSTER_REBUILD_INVALID;
    uint32_t ns = get32(m + STAFF_COUNT), st = get32(m + STAFF_TABLE);
    uint32_t nc = get32(m + CLUB_COUNT), cl = get32(m + CLUB_TABLE);
    uint32_t nn = get32(m + NATION_COUNT), sr = get32(m + STAFF_ROWS);
    uint32_t manager = get32(m + CONTRACT_MANAGER), contracts = 0, contract_count = 0;
    if ((uint64_t)nn * 2 > nc ||
        (ns && !span(size, st, (uint64_t)ns * STAFF_SIZE)) ||
        (nc && !span(size, cl, (uint64_t)nc * CLUB_SIZE))) return ROSTER_REBUILD_INVALID;
    uint32_t clubs = nc - 2 * nn;
    if (sr && manager) {
        if (!span(size, sr, (uint64_t)ns * STAFF_ROW_SIZE) || !span(size, manager, 12))
            return ROSTER_REBUILD_INVALID;
        contracts = get32(m + manager);
        contract_count = get32(m + manager + 8); /* used, +4 is capacity: original 0x4c79cd..4c7aac */
        if (contract_count > get32(m + manager + 4) ||
            (contract_count && !span(size, contracts, (uint64_t)contract_count * CONTRACT_SIZE)))
            return ROSTER_REBUILD_INVALID;
    }
    Pairs p = {0};
    RosterRebuildResult result = ROSTER_REBUILD_OK;
    for (uint32_t c = 0; c < clubs; c++) {
        uint32_t cp = cl + c * CLUB_SIZE;
        if (get32(m + cp) != c) { result = ROSTER_REBUILD_INVALID; goto done; }
        for (uint32_t slot = 0; slot < 50; slot++) {
            uint32_t staff = get32(m + cp + 0xd7 + 4 * slot);
            if (!staff) continue;
            if (!span(size, staff, STAFF_SIZE)) { result = ROSTER_REBUILD_INVALID; goto done; }
            if (!add(&p, c, staff)) { result = ROSTER_REBUILD_NO_MEMORY; goto done; }
        }
    }
    for (uint32_t i = 0; i < ns; i++) {
        uint32_t staff = st + i * STAFF_SIZE;
        const uint8_t *s = m + staff;
        unsigned job = s[0x3d];
        if (!get32(s + 0x61) || (job != 11 && job != 12 && job != 13 && job != 15)) continue;
        if (get32(s) != i) { result = ROSTER_REBUILD_INVALID; goto done; }
        uint32_t active = get32(s + 0x39), id;
        if (active) {
            if (!club_id(m, active, cl, nc, &id)) { result = ROSTER_REBUILD_INVALID; goto done; }
            if (id < clubs && !add(&p, id, staff)) { result = ROSTER_REBUILD_NO_MEMORY; goto done; }
        }
        if (!sr || !manager) continue;
        const uint8_t *row = m + sr + (uint64_t)i * STAFF_ROW_SIZE;
        int32_t loan = (int32_t)get32(row + 4), main = (int32_t)get32(row);
        if (loan < 0 || main < 0) continue;
        if ((uint32_t)loan >= contract_count || (uint32_t)main >= contract_count) {
            if (creating) continue;
            result = ROSTER_REBUILD_INVALID;
            goto done;
        }
        const uint8_t *lc = m + contracts + (uint64_t)(uint32_t)loan * CONTRACT_SIZE;
        const uint8_t *mc = m + contracts + (uint64_t)(uint32_t)main * CONTRACT_SIZE;
        uint32_t parent = get32(mc + 4), borrower = get32(lc + 4);
        if (get32(mc) != i || get32(lc) != i || parent >= clubs || borrower >= clubs) {
            if (creating) continue;
            result = ROSTER_REBUILD_INVALID;
            goto done;
        }
        /* The parent retains a roster slot while +39 names the borrower:
         * end_loan 0x4d09bd removes borrower membership, 0x4d0ad0 merely
         * restores +39 and never calls the add-to-parent function. */
        if (!add(&p, parent, staff)) { result = ROSTER_REBUILD_NO_MEMORY; goto done; }
    }
    for (size_t i = 0; i < p.count; i++)
        if (emit(p.pairs[i].club, p.pairs[i].staff, context)) {
            result = ROSTER_REBUILD_EMIT_FAILED;
            break;
        }
done:
    free(p.pairs);
    free(p.keys);
    return result;
}

RosterRebuildResult roster_rebuild(const uint8_t *m, uint64_t size,
                                  RosterRebuildEmit emit, void *context)
{
    return rebuild(m, size, emit, context, 0);
}

RosterRebuildResult roster_rebuild_during_creation(const uint8_t *m, uint64_t size,
                                                  RosterRebuildEmit emit, void *context)
{
    return rebuild(m, size, emit, context, 1);
}

RosterRebuildResult roster_rebuild_live(const uint8_t *m, uint64_t size,
                                       RosterRebuildEmit emit, void *context)
{
    return rebuild(m, size, emit, context, 1);
}
