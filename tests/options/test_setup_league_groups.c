#include "../../src/recomp_rt/win/setup_league_groups.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
unsigned season_domestic_setup_region(unsigned index){return index>=35?SEASON_UPDATE_ASIA:0;}
static void verify_divisions(void)
{
    enum {
        NATIONS = 0x20000, ITALY = NATIONS, ENGLAND = NATIONS + 0x122, COMPS = 0x30000,
        SERIE_A = COMPS + 0x6b, SERIE_B = COMPS + 2 * 0x6b, ENGLISH_TOP = COMPS + 3 * 0x6b,
        ENGLISH_SECOND = COMPS + 4 * 0x6b, DORMANT = COMPS + 5 * 0x6b,
        CONFERENCE = COMPS + 6 * 0x6b, CLUBS = 0x40000, CLUB_SIZE = 0x245, FIXTURE = 0x50000
    };
    wr32(g_mem, 0xae23a8, NATIONS);
    wr32(g_mem, 0xae2350, 2);
    wr32(g_mem, 0xae23d0, COMPS);
    wr32(g_mem, 0xae2378, 7);
    wr32(g_mem, 0xae23b4, CLUBS);
    wr32(g_mem, 0xae235c, 16);
    wr32(g_mem, 0x9cf570, 1);
    wr32(g_mem, 0x9cf574, 2);
    wr32(g_mem, 0x9cf5bc, 3);
    wr32(g_mem, 0x9cf5c0, 4);
    wr32(g_mem, 0x9cf69c, 6);
    uint32_t records[] = {SERIE_A, SERIE_B, ENGLISH_TOP, ENGLISH_SECOND, DORMANT, CONFERENCE};
    for (unsigned i = 0; i < sizeof records / sizeof *records; i++) {
        uint32_t nation = (i < 2 || i == 4) ? ITALY : ENGLAND;
        wr32(g_mem, records[i] + 0x5d, nation);
        for (unsigned j = 0; j < 2; j++) {
            uint32_t club = CLUBS + (2 * i + j) * CLUB_SIZE;
            wr32(g_mem, club + 0x53, nation);
            wr32(g_mem, club + 0x57, records[i]);
        }
    }

    playable_divisions_reset();
    playable_divisions_scan(2001);
    assert(playable_divisions_count(ITALY) == 2);
    assert(playable_divisions_count(ENGLAND) == 2);
    assert(playable_division_toggle(ITALY, SERIE_A, 1));
    assert(playable_division_toggle(ENGLAND, ENGLISH_SECOND, 1));
    assert(playable_club_allowed(CLUBS));
    assert(!playable_club_allowed(CLUBS + 2 * CLUB_SIZE));
    assert(!playable_division_allowed(ITALY, DORMANT));
    assert(!playable_division_allowed(ENGLAND, ENGLISH_TOP));
    assert(playable_division_allowed(ENGLAND, ENGLISH_SECOND));
    assert(!playable_division_toggle(ENGLAND, ENGLISH_SECOND, 0));

    wr32(g_mem, FIXTURE + 0x14, SERIE_B);
    wr32(g_mem, FIXTURE + 0x1c, CLUBS + 2 * CLUB_SIZE);
    wr32(g_mem, FIXTURE + 0x20, CLUBS + 3 * CLUB_SIZE);
    assert(rt_playable_match_background(FIXTURE));
    wr32(g_mem, FIXTURE + 0x20, CLUBS);
    assert(!rt_playable_match_background(FIXTURE));

    unsigned size = playable_divisions_tail_size(), base = 1;
    assert(size);
    uint8_t *saved = malloc(size);
    assert(saved);
    playable_divisions_tail_write(saved);
    playable_divisions_reset();
    assert(playable_division_allowed(ITALY, SERIE_B));
    assert(playable_divisions_tail_read(saved, size, &base) && !base);
    assert(!playable_division_allowed(ITALY, SERIE_B));
    free(saved);

    g_mem[ENGLAND + 0x11c] = 6;
    playable_divisions_scan(2001);
    assert(playable_divisions_count(ENGLAND) == 3);
    assert(playable_division_toggle(ENGLAND, CONFERENCE, 1));
    g_mem[ENGLAND + 0x11c] = 2;
    playable_division_validate(ENGLAND);
    assert(playable_division_allowed(ENGLAND, ENGLISH_TOP));
    assert(!playable_division_allowed(ITALY, SERIE_B));
}

int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);uint32_t base=0x10000,nation=0x20000;
 wr32(g_mem,CONTINENT_TABLE,base);wr32(g_mem,CONTINENT_COUNT,6);
 for(unsigned i=0;i<6;i++){wr32(g_mem,base+i*CONTINENT_SIZE,i);wr32(g_mem,0x9cfa08+i*4,i);}
 wr32(g_mem,nation+NATION_CONTINENT,base+SEASON_CONF_ASIA*CONTINENT_SIZE);
 memcpy(g_mem+nation+83,"KOR ",4);assert(league_continent(29,nation)==base+SEASON_CONF_ASIA*CONTINENT_SIZE);
 memcpy(g_mem+nation+83,"CDS",4);assert(league_continent(29,nation)==base+SEASON_CONF_ASIA*CONTINENT_SIZE);
 memcpy(g_mem+nation+83,"AUS",4);assert(league_continent(35,nation)==base+SEASON_CONF_OCEANIA*CONTINENT_SIZE);
 verify_divisions();
 free(g_mem);puts("League geography, division selection, quick results and saved selections passed");
}
