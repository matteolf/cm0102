#ifndef GOLD_CLEAN_ZIPS_H
#define GOLD_CLEAN_ZIPS_H
#include <stddef.h>
/* Creates ZIP-alleggeriti below source; originals are never overwritten. */
int player_zip_clean_folder(const char *source,char *output,size_t room);
#endif
