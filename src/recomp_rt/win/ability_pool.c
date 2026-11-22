/* Original 0x5d395c..0x5d3a0c builds a sorted CA multiset and player
 * pointer list once. 0x5d5882..0x5d58de later indexes both with PLAYER_N.
 * Appending intake players invalidates their lengths. Rebuild at the next
 * daily boundary, never while the original is using either table. */
#include "../rt.h"
#include "../rt_host.h"
#include "historical_attributes.h"
#include <stdio.h>
static uint32_t pool_count;
void historical_ability_pool_prepare(void)
{
 uint32_t n=rd32(g_mem,0xae236cu),a=rd32(g_mem,0xae2d20u),b=rd32(g_mem,0xae2d24u);
 if(n>1000000u)rt_fatal("invalid player ability pool count");
 if((a||b)&&(!pool_count||pool_count!=n||!a||!b||rt_block_size(a)<n*2u||rt_block_size(b)<n*4u)){
  /* Native cleanup uses free and NULLs these same globals (0x8303f4).
   * Leave setup to the original so sorting/RNG/development stay native. */
  rt_free(a);rt_free(b);wr32(g_mem,0xae2d20u,0);wr32(g_mem,0xae2d24u,0);
  g_mem[0x9cd236u]=1;
  fprintf(stderr,"recomp: player ability distribution rebuilt for %u players after table growth/load\n",n);
 }
 pool_count=n;
}
