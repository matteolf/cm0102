#define _POSIX_C_SOURCE 200809L
#include "win.h"
#include "intake_preference_sort.h"
#include "qsort6.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <time.h>
uint8_t *g_mem;
static double seconds(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}
static void row(uint8_t *p,unsigned id,unsigned type){wr32(p,0,id);p[4]=type;p[5]=(uint8_t)(id%10);}
int main(void)
{
 enum { MANAGER=0x100000,BASE=0x200000,STAFF=0x1800000,INITIAL=20000,ADDED=300 };
 g_mem=calloc(1,0x2000000);uint8_t *reference=malloc((INITIAL+ADDED)*6);assert(g_mem&&reference);
 wr32(g_mem,MANAGER+0x3c,BASE);wr32(g_mem,MANAGER+0x40,INITIAL+ADDED);wr32(g_mem,MANAGER+0x44,INITIAL);
 for(unsigned i=0;i<INITIAL;i++)row(g_mem+BASE+i*6,i*2,1);
 memcpy(reference,g_mem+BASE,INITIAL*6);
 intake_preference_sort_begin(MANAGER,50000);
 double native_time=0,fast_time=0;
 qsort6_stack stack={g_mem,0x80000,BASE,0,0,0,0,0x7c6d40};
 for(unsigned i=0;i<ADDED;i++){
  unsigned id=i*2+1,n=INITIAL+i+1;wr32(g_mem,STAFF,id);intake_preference_sort_scope(STAFF);
  /* The native caller leaves the old staff pointer's upper bytes in the slot. */
  for(unsigned type=1;type<=64;type++){
   assert(intake_preference_delete_empty(STAFF,type,0x7abde2));
   assert(intake_preference_delete_empty(STAFF,0x01800000u|type,0x7abde2));
   assert(intake_preference_delete_empty(STAFF,0xffffff00u|type,0x7abde2));
  }
  assert(!intake_preference_delete_empty(STAFF,0x01800000u,0x7abde2));
  assert(!intake_preference_delete_empty(STAFF,0x01800041u,0x7abde2));
  assert(!intake_preference_delete_empty(STAFF,0xffffffffu,0x7abde2));
  assert(!intake_preference_delete_empty(STAFF,0x01800001u,0x1234));
  assert(!intake_preference_delete_empty(STAFF+4,0x01800001u,0x7abde2));
  row(g_mem+BASE+(n-1)*6,id,1);row(reference+(n-1)*6,id,1);wr32(g_mem,MANAGER+0x44,n);
  assert(!intake_preference_sort_append(BASE,n,5,0x7c6bdf));
  assert(!intake_preference_sort_append(BASE,n,6,0x1234));
  double t=seconds();assert(intake_preference_sort_append(BASE,n,6,0x7c6bdf));fast_time+=seconds()-t;
  t=seconds();qsort6(reference,n,6,&stack);native_time+=seconds()-t;
  assert(!memcmp(reference,g_mem+BASE,n*6));
 }
 wr32(g_mem,STAFF,0);intake_preference_sort_scope(STAFF);assert(!intake_preference_delete_empty(STAFF,0x01800001u,0x7abde2));
 intake_preference_sort_end();assert(!intake_preference_sort_append(BASE,INITIAL+ADDED,6,0x7c6bdf));
 /* Wildcard/duplicate/unsorted input must retain the original implementation. */
 for(unsigned bad=0;bad<3;bad++){
  row(g_mem+BASE,10,1);row(g_mem+BASE+6,bad==2?9:10,bad==0?255:1);wr32(g_mem,MANAGER+0x44,2);
  intake_preference_sort_begin(MANAGER,50000);wr32(g_mem,STAFF,11);intake_preference_sort_scope(STAFF);
  row(g_mem+BASE+12,11,1);wr32(g_mem,MANAGER+0x44,3);
  uint8_t before[18];memcpy(before,g_mem+BASE,18);
  assert(!intake_preference_sort_append(BASE,3,6,0x7c6bdf)&&!memcmp(before,g_mem+BASE,18));intake_preference_sort_end();
 }
 printf("PASS %u exact matches against original-compatible qsort6; %u absent searches avoided; incremental %.6fs versus full sorts %.6fs (synthetic only)\n",ADDED,ADDED*64*3,fast_time,native_time);
 free(reference);free(g_mem);
}
