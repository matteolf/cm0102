#ifndef GOLD_FILE_LIST_PATHS_H
#define GOLD_FILE_LIST_PATHS_H
#include <stdint.h>
/* Checks never alter a filename; prepare_open may restore one recorded NUL. */
void file_list_paths_check(const char *phase);
void file_list_paths_prepare_open(uint32_t path,uint32_t caller);
#endif
