#include "roster.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef ROSTER_TEST_ALLOC_FAILURE
static int fail_allocation;
void *__real_malloc(size_t size);
void *__real_realloc(void *p, size_t size);
void *__wrap_malloc(size_t size) { return fail_allocation ? NULL : __real_malloc(size); }
void *__wrap_realloc(void *p, size_t size) { return fail_allocation ? NULL : __real_realloc(p, size); }

static void allocation_failure(void)
{
    Roster r = {0};
    fail_allocation = 1;
    assert(roster_add(&r, 1, 1) == ROSTER_NO_MEMORY);
    assert(!r.count && !r.members && !r.capacity);
    fail_allocation = 0;
    assert(roster_add(&r, 1, 1) == ROSTER_OK);
    uint8_t data[20];
    assert(roster_encode(&r, data, sizeof data, NULL) == ROSTER_OK);
    for (uint32_t i = 2; i <= 16; i++) assert(roster_add(&r, 1, i) == ROSTER_OK);
    RosterMember *before = r.members;
    fail_allocation = 1;
    assert(roster_add(&r, 1, 17) == ROSTER_NO_MEMORY);
    assert(r.members == before && r.count == 16 && roster_owner(&r, 16) == 1);
    assert(roster_decode(&r, data, sizeof data) == ROSTER_NO_MEMORY);
    assert(r.members == before && r.count == 16 && roster_owner(&r, 16) == 1);
    /* A move needs no allocation, including into a previously empty club. */
    assert(roster_transfer(&r, 16, 1, 9) == ROSTER_OK);
    assert(roster_owner(&r, 16) == 9);
    fail_allocation = 0;
    roster_destroy(&r);
}
#endif

static void large_clubs(void)
{
    Roster r = {0}, restored = {0};
    for (uint32_t i = 5000; i > 0; i--) assert(roster_add(&r, 7, i) == ROSTER_OK);
    assert(roster_count(&r, 7) == 5000);
    assert(roster_add(&r, 8, 5000) == ROSTER_EXISTS);
    for (uint32_t i = 1; i <= 3000; i++) assert(roster_transfer(&r, i, 7, 8) == ROSTER_OK);
    assert(roster_count(&r, 7) == 2000 && roster_count(&r, 8) == 3000);
    assert(roster_transfer(&r, 5000, 8, 9) == ROSTER_WRONG_CLUB);
    assert(roster_owner(&r, 5000) == 7);
    assert(roster_remove(&r, 8, 5000) == ROSTER_WRONG_CLUB);
    assert(roster_remove(&r, 7, 5000) == ROSTER_OK);
    assert(roster_remove(&r, 7, 5000) == ROSTER_NOT_FOUND);
    assert(roster_owner(&r, 5000) == ROSTER_NONE);

    uint32_t first[4] = {0, 0, 0, 0xdeadbeefu};
    assert(roster_list(&r, 8, first, 3) == 3000);
    assert(first[0] == 1 && first[1] == 2 && first[2] == 3 && first[3] == 0xdeadbeefu);
    size_t size;
    assert(roster_encode(&r, NULL, 0, &size) == ROSTER_OK);
    uint8_t *data = malloc(size);
    assert(data);
    memset(data, 0xab, size);
    assert(roster_encode(&r, data, size - 1, NULL) == ROSTER_BUFFER_SMALL);
    for (size_t i = 0; i < size; i++) assert(data[i] == 0xab);
    assert(roster_encode(&r, data, size, NULL) == ROSTER_OK);
    assert(roster_decode(&restored, data, size) == ROSTER_OK);
    assert(restored.count == r.count);
    for (uint32_t i = 0; i <= 5001; i++) assert(roster_owner(&r, i) == roster_owner(&restored, i));
    assert(roster_count(&restored, 8) == 3000);

    /* Every truncated prefix must leave a previously populated destination intact. */
    for (size_t n = 0; n < size; n++) {
        assert(roster_decode(&restored, data, n) == ROSTER_INVALID);
        assert(restored.count == r.count && roster_owner(&restored, 1) == 8);
    }
    data[0] ^= 1;
    assert(roster_decode(&restored, data, size) == ROSTER_INVALID);
    data[0] ^= 1;
    memcpy(data + 20, data + 12, 4); /* duplicate staff ID */
    assert(roster_decode(&restored, data, size) == ROSTER_INVALID);
    assert(restored.count == r.count && roster_owner(&restored, 3001) == 7);
    memset(data + 8, 0xff, 4);       /* implausible record count */
    assert(roster_decode(&restored, data, size) == ROSTER_INVALID);
    assert(restored.count == r.count);
    free(data);
    roster_destroy(&r);
    roster_destroy(&restored);
}

static void format(void)
{
    static const uint8_t expected[] = {
        'B','E','R','O','S','T','0','1', 1,0,0,0,
        0x78,0x56,0x34,0x12, 0xef,0xcd,0xab,0x09
    };
    Roster r = {0};
    uint8_t data[sizeof expected + 1];
    assert(roster_add(&r, 0x09abcdefu, 0x12345678u) == ROSTER_OK);
    assert(roster_encode(&r, data, sizeof data, NULL) == ROSTER_OK);
    assert(!memcmp(data, expected, sizeof expected));
    assert(roster_decode(&r, data, sizeof data) == ROSTER_INVALID); /* trailing data */
    assert(roster_decode(&r, expected, sizeof expected) == ROSTER_OK);
    assert(roster_owner(&r, 0x12345678u) == 0x09abcdefu);
    assert(roster_add(&r, ROSTER_NONE, 2) == ROSTER_INVALID);
    assert(roster_add(&r, 2, ROSTER_NONE) == ROSTER_INVALID);
    assert(roster_transfer(&r, 1, 0, ROSTER_NONE) == ROSTER_INVALID);
    assert(roster_decode(&r, NULL, 0) == ROSTER_INVALID);
    roster_destroy(&r);
    assert(!r.members && !r.count && !r.capacity);
    assert(roster_add(&r, 0, 0) == ROSTER_OK); /* zero is a valid stable ID */
    assert(roster_remove(&r, 0, 0) == ROSTER_OK);
    assert(roster_encode(&r, data, sizeof data, NULL) == ROSTER_OK);
    assert(roster_add(&r, 1, 1) == ROSTER_OK);
    assert(roster_decode(&r, data, 12) == ROSTER_OK); /* empty save clears old contents */
    assert(!r.count && !r.members);
    roster_destroy(&r);
}

static uint32_t random32(uint32_t *state)
{
    *state = *state * 1664525u + 1013904223u;
    return *state;
}

static void model(void)
{
    enum { PLAYERS = 1024, CLUBS = 9 };
    uint32_t owner[PLAYERS], seed = 10102;
    Roster r = {0};
    for (size_t i = 0; i < PLAYERS; i++) owner[i] = ROSTER_NONE;
    for (int turn = 0; turn < 30000; turn++) {
        uint32_t staff = (random32(&seed) >> 16) % PLAYERS;
        uint32_t club = (random32(&seed) >> 16) % CLUBS;
        unsigned action = (random32(&seed) >> 16) % 3;
        if (action == 0) {
            RosterResult want = owner[staff] == ROSTER_NONE ? ROSTER_OK : ROSTER_EXISTS;
            assert(roster_add(&r, club, staff) == want);
            if (want == ROSTER_OK) owner[staff] = club;
        } else if (action == 1) {
            RosterResult want = owner[staff] == ROSTER_NONE ? ROSTER_NOT_FOUND :
                                owner[staff] != club ? ROSTER_WRONG_CLUB : ROSTER_OK;
            assert(roster_remove(&r, club, staff) == want);
            if (want == ROSTER_OK) owner[staff] = ROSTER_NONE;
        } else {
            uint32_t from = (random32(&seed) >> 16) % CLUBS;
            RosterResult want = owner[staff] == ROSTER_NONE ? ROSTER_NOT_FOUND :
                                owner[staff] != from ? ROSTER_WRONG_CLUB : ROSTER_OK;
            assert(roster_transfer(&r, staff, from, club) == want);
            if (want == ROSTER_OK) owner[staff] = club;
        }
        if (turn % 100) continue;
        size_t counts[CLUBS] = {0};
        for (uint32_t i = 0; i < PLAYERS; i++) {
            assert(roster_owner(&r, i) == owner[i]);
            if (owner[i] != ROSTER_NONE) counts[owner[i]]++;
        }
        for (uint32_t i = 0; i < CLUBS; i++) assert(roster_count(&r, i) == counts[i]);
    }
    roster_destroy(&r);
}

int main(void)
{
#ifdef ROSTER_TEST_ALLOC_FAILURE
    allocation_failure();
#endif
    large_clubs();
    format();
    model();
    puts("roster: large clubs, transfers, codec, malformed input and reference model passed");
    return 0;
}
