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
 fprintf(stderr,"recomp: startup BEGIN %s: staff=%u players=%u clubs=%u date=%u/%u\n",phase,rd32(g_mem,0xae2364u),rd32(g_mem,0xae236cu),rd32(g_mem,0xae235cu),rd16(g_mem,0xae2c90u),rd16(g_mem,0xae2c92u));fflush(stderr);return startup_clock();
}
static inline void startup_end(const char *phase,uint64_t start) {
 uint64_t now=startup_clock();fprintf(stderr,"recomp: startup %s %s: %.3f seconds\n",rt_unwinding?"INTERRUPTED":"END",phase,now>=start?(double)(now-start)/1000000.0:0.0);fflush(stderr);
}
#define STARTUP_PHASE(label,operation) do {uint64_t startup_time_=startup_begin(label);operation;startup_end(label,startup_time_);} while(0)
#endif

