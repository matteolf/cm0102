/* Original constructor 0x7bfd50, called once at create_game 0x828ebb.
 * Its language loop spans 0x7c00fe..0x7c0271, with the next-person label
 * at 0x7c025d. Only tagged, unadmitted historical reserve skips that pass. */
#include "startup_log.h"
static int history_loading;
static uint32_t skipped;
static uint64_t started;
int gold_history_person(uint32_t person, uint32_t index)
{
    int dormant = g_mem[person + 0x5f] == 6 && g_mem[person + 0x6d] == 0xbd &&
        !rd32(g_mem, person + 0x39) && !rd32(g_mem, person + 0x61);
    if (history_loading) {
        if (!(index % 8192u)) {
            uint64_t now = host_unix_time_us();
            fprintf(stderr, "recomp: player histories: %u/%u person slots, %u dormant skipped, %.3f seconds\n",
                index, rd32(g_mem, 0xae2364u), skipped,
                now >= started ? (double)(now-started)/1000000.0 : 0.0);
            fflush(stderr);
        }
        if (dormant) ++skipped;
    }
    return !dormant;
}
void o_007bfd50(void);
RT_WRAP(007bfd50, timed_player_histories)
{
    skipped = 0; history_loading = 1;
    started = startup_begin("player histories and languages");
    o_007bfd50();
    startup_end("player histories and languages", started);
    fprintf(stderr, "recomp: player histories: %u dormant slots excluded from language initialization\n", skipped);
    fflush(stderr); history_loading = 0;
}
