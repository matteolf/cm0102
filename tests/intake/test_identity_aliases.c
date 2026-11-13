/* Exercise the production alias index with dead stripping of game services. */
#include "../../src/recomp_rt/win/historical_intake.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
uint8_t *g_mem;
int main(void)
{
 assert(map_init(&aliases,12));
 assert(index_aliases("Cristiano Ronaldo","Santos Aveiro","Cristiano Ronaldo",1985,35,"Portugal",8));
 uint8_t r[432]={0};strcpy((char*)r+32,"Cristiano");strcpy((char*)r+84,"Ronaldo");strcpy((char*)r+300,"Portugal");wr16(r,188,1985);wr16(r,190,35);
 assert(alias_present(r)==8);
 wr16(r,190,36);assert(!alias_present(r));wr16(r,190,35);
 strcpy((char*)r+300,"Brazil");assert(!alias_present(r));strcpy((char*)r+300,"Portugal");
 wr32(r,192,1);assert(!alias_present(r));wr32(r,192,0);
 assert(index_aliases("Other","Person","Cristiano Ronaldo",1985,35,"Portugal",9));
 assert(alias_present(r)==UINT32_MAX); /* ambiguous: never select either ID */
 map_free(&aliases);assert(map_init(&aliases,4)&&map_init(&nations,4));
 g_mem=calloc(1,1024);assert(g_mem);wr32(g_mem,64,7);assert(map_put(&nations,"portugal",64));
 assert(index_aliases("Cristiano Ronaldo","Santos Aveiro","Cristiano Ronaldo",1985,35,"nation7",10));
 assert(alias_present(r)==10); /* national IDs survive translated nation labels */
 map_free(&aliases);map_free(&nations);free(g_mem);puts("PASS full/common aliases require exact birth date and nationality; ambiguity retained");
}
