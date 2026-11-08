/* Enabled for the game target; standalone native tests retain standard stdio. */
#ifndef GOLD_DIAGNOSTICS_H
#define GOLD_DIAGNOSTICS_H
#ifdef GOLD_DIAGNOSTIC_LOG
#include <stdio.h>
#include <stdint.h>
int gold_log_fprintf(FILE *stream, const char *format, ...) __attribute__((format(printf,2,3)));
uint64_t gold_log_time_us(void);
int gold_log_open_file(const char *path);
void gold_log_close_file(void);
#define fprintf gold_log_fprintf
#endif
#endif
