#ifndef GOLD_STARTUP_LOG_H
#define GOLD_STARTUP_LOG_H
#include "../host.h"
#include "win.h"
static inline uint64_t startup_clock(void) {
#ifdef GOLD_DIAGNOSTIC_LOG
 return gold_log_time_us();
#else
 return host_unix_time_us();
#endif
}
static inline uint64_t startup_begin(const char *phase) {
 uint64_t start = startup_clock();
 fprintf(stderr,"recomp: startup BEGIN %s: person_slots=%u player_records=%u clubs=%u date=%u/%u\n",phase,g_mem?rd32(g_mem,0xae2364u):0,g_mem?rd32(g_mem,0xae236cu):0,g_mem?rd32(g_mem,0xae235cu):0,g_mem?rd16(g_mem,0xae2c90u):0,g_mem?rd16(g_mem,0xae2c92u):0);fflush(stderr);return start;
}
static inline void startup_end(const char *phase,uint64_t start) {
 uint64_t now=startup_clock();fprintf(stderr,"recomp: startup %s %s: %.3f seconds\n",rt_unwinding?"INTERRUPTED":"END",phase,now>=start?(double)(now-start)/1000000.0:0.0);fflush(stderr);
}
#define STARTUP_PHASE(label,operation) do {uint64_t startup_time_=startup_begin(label);operation;startup_end(label,startup_time_);} while(0)
#endif

