#ifndef GOLD_PREPARED_NAMES_H
#define GOLD_PREPARED_NAMES_H
#include "seasons_zip.h"
/* Immutable host-side data only. Keyed by exact inputs and format version. */
int prepared_names_read(const char key[65],unsigned *changed,int *added,
                        unsigned char *blocks[4],size_t sizes[4]);
int prepared_names_write(const char key[65],unsigned changed,int added,
                         unsigned char *const blocks[4],const size_t sizes[4]);
#endif
