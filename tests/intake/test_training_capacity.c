/* Exercise the actual static helper, discarding unrelated intake functions at
 * link time. Reproduce the exact allocation size from the user's crash log. */
#include "../../src/recomp_rt/win/historical_intake.c"
#include <assert.h>
uint8_t *g_mem;
static uint32_t allocated,table=0x1000000u,reallocations;
uint32_t rt_block_size(uint32_t p){assert(p==table);return allocated;}
uint32_t rt_realloc(uint32_t p,uint32_t bytes,int inplace){assert(p==table&&!inplace);allocated=bytes;reallocations++;return p;}
int main(void)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);
 uint32_t manager=0x1700000u,pn=97706u;
 wr32(g_mem,0xde1f44u,manager);wr32(g_mem,manager+0x651d,table);
 wr32(g_mem,PLAYER_N,pn);allocated=586240u;
 memset(g_mem+table,0xa5,allocated);
 assert(training_reserve(410150u)&&reallocations==1&&allocated==410624u*6u);
 for(uint32_t i=0;i<pn*6u;i++)assert(g_mem[table+i]==0xa5);
 for(uint32_t i=pn;i<410624u;i++)for(unsigned j=0;j<6;j++)assert(g_mem[table+i*6u+j]==(j==0));
 /* Original rounded block can fit an additional complete row. */
 pn=1;wr32(g_mem,PLAYER_N,pn);allocated=16;reallocations=0;
 memset(g_mem+table,0xa5,16);assert(training_reserve(2)&&!reallocations);
 for(unsigned j=0;j<6;j++){assert(g_mem[table+j]==0xa5);assert(g_mem[table+6+j]==(j==0));}
 allocated=5;assert(!training_reserve(2));
 allocated=16;assert(!training_reserve(1000001));
 free(g_mem);puts("PASS exact 97706-player padded allocation, 410150-player expansion, preserved live rows, initialized spare rows, no-growth padding and invalid capacities");
}
