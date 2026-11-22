#include "rt.h"
#include "historical_attributes.h"
#include <assert.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
uint8_t *g_mem;
static unsigned frees;
uint32_t rt_block_size(uint32_t p){assert(p==0x1000||p==0x2000);return p==0x1000?8:16;}
void rt_free(uint32_t p){if(p){assert(p==0x1000||p==0x2000);frees++;}}
void rt_fatal(const char *f,...){(void)f;abort();}
int main(void)
{
 g_mem=calloc(1,0xaf0000);assert(g_mem);
 wr32(g_mem,0xae236c,4);historical_ability_pool_prepare();assert(!frees);
 wr32(g_mem,0xae2d20,0x1000);wr32(g_mem,0xae2d24,0x2000);
 g_mem[0x9cd236]=0;historical_ability_pool_prepare();assert(!frees&&!g_mem[0x9cd236]);
 /* Appending into allocator padding is still growth, not a usable row. */
 wr32(g_mem,0xae236c,5);historical_ability_pool_prepare();
 assert(frees==2&&g_mem[0x9cd236]==1&&!rd32(g_mem,0xae2d20)&&!rd32(g_mem,0xae2d24));
 historical_ability_pool_prepare();assert(frees==2);
 /* A loaded short table also cannot be reused even if the count is equal. */
 wr32(g_mem,0xae2d20,0x1000);wr32(g_mem,0xae2d24,0x2000);g_mem[0x9cd236]=0;
 historical_ability_pool_prepare();assert(frees==4&&g_mem[0x9cd236]);
 free(g_mem);puts("PASS native CA distribution invalidated only at daily boundary after growth or short loaded table");
}
