#include "win.h"
#include "options.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
Cpu cpu; uint8_t *g_mem; int rt_unwinding;
static int enabled;
int options_bool(OptionId id){assert(id==OPT_THREE_COLUMN_SQUADS);return enabled;}
uint32_t rt_alloc_zero(uint32_t bytes){assert(bytes==12);return 0x900000;}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);
 const uint8_t original[]={6,5,30,16,6,5,30,16};
 memcpy(g_mem+0x1000,original,sizeof original);
 /* The original array is followed immediately by the roster LLIST. */
 memset(g_mem+0x1008,0x5a,14);
 assert(rt_squad_three_weights(0x1000)==0x1000);
 enabled=1;
 uint32_t at=rt_squad_three_weights(0x1000);
 for(unsigned i=0;i<12;i++)assert(rd8(g_mem,at+i)==original[i%4]);
 for(unsigned i=0;i<14;i++)assert(rd8(g_mem,0x1008+i)==0x5a);
 enabled=0;assert(rt_squad_three_weights(0x1000)==0x1000);
 free(g_mem);puts("original squad weights: three groups; original list intact; option off restores two groups");
}
