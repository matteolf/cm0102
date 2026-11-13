/* Original 0x7c6a30 appends one 6-byte row then sorts the entire bank.
 * During intake keep the sorted prefix and insert that row by its exact key.
 * Only the verified append/delete call sites participate; all other callers,
 * duplicate/wildcard keys and malformed banks keep the original path. */
#include "intake_preference_sort.h"
#include "../rt.h"
#include <stdlib.h>
#include <stdio.h>
static uint32_t owner,staff_limit,scope_staff,scope_id;
static int enabled,empty_scope;
static uint64_t sorts_avoided,deletes_avoided,moved;
static int order(const uint8_t *a,const uint8_t *b)
{
 uint32_t x=rd32(a,0),y=rd32(b,0);
 if(x!=y)return x<y?-1:1;
 return (int)(int8_t)a[4]-(int)(int8_t)b[4];
}
void intake_preference_sort_begin(uint32_t manager,uint32_t staff_count)
{
 fprintf(stderr,"recomp: intake engine build=2026-11-13-08; checking native preference bank\n");
 owner=manager;staff_limit=staff_count;scope_staff=0;enabled=empty_scope=0;
 sorts_avoided=deletes_avoided=moved=0;
 const char *off=getenv("RECOMP_INTAKE_FAST");
 if(!manager||!staff_count||staff_count>2000000u||(off&&!strcmp(off,"off")))return;
 uint32_t base=rd32(g_mem,manager+0x3c),n=rd32(g_mem,manager+0x44),cap=rd32(g_mem,manager+0x40);
 if(n>cap||(!base&&n)||(uint64_t)base+(uint64_t)n*6u>UINT32_MAX)return;
 for(uint32_t i=0;i<n;i++){
  const uint8_t *r=g_mem+base+i*6u;
  if(rd32(r,0)>=staff_count||r[4]<1||r[4]>64||(i&&order(r-6,r)>=0))return;
 }
 enabled=1;
 fprintf(stderr,"recomp: intake preference sorted prefix validated: %u rows; incremental inserts enabled\n",n);
}
void intake_preference_sort_scope(uint32_t staff)
{
 scope_staff=staff;empty_scope=0;
 if(!enabled||!staff)return;
 scope_id=rd32(g_mem,staff);if(scope_id>=staff_limit){scope_staff=0;return;}
 uint32_t base=rd32(g_mem,owner+0x3c),n=rd32(g_mem,owner+0x44),lo=0,hi=n;
 if(n>rd32(g_mem,owner+0x40)||(!base&&n)||(uint64_t)base+(uint64_t)n*6u>UINT32_MAX){enabled=0;return;}
 while(lo<hi){uint32_t mid=lo+(hi-lo)/2;if(rd32(g_mem,base+mid*6u)<scope_id)lo=mid+1;else hi=mid;}
 empty_scope=lo==n||rd32(g_mem,base+lo*6u)!=scope_id;
}
int intake_preference_delete_empty(uint32_t staff,uint32_t type,uint32_t caller)
{
 /* CALL_SITES verifies original 0x7abddd -> 0x7c6bf0 at generation time. */
 /* The caller writes only the category byte into a reused DWORD stack slot;
  * original 0x7c6c0e consumes only that byte. Upper bits are not category data. */
 type&=0xffu;
 if(!enabled||!empty_scope||!scope_staff||staff!=scope_staff||rd32(g_mem,staff)!=scope_id||type<1||type>64||caller!=0x7abde2u)return 0;
 deletes_avoided++;return 1;
}
int intake_preference_sort_append(uint32_t base,uint32_t n,uint32_t width,uint32_t caller)
{
 /* CALL_SITES verifies original 0x7c6bda -> qsort at generation time. */
 if(!enabled||!scope_staff||caller!=0x7c6bdfu||width!=6||!base||!n||n>rd32(g_mem,owner+0x40)||(uint64_t)base+(uint64_t)n*6u>UINT32_MAX||base!=rd32(g_mem,owner+0x3c)||n!=rd32(g_mem,owner+0x44))return 0;
 uint8_t row[6];memcpy(row,g_mem+base+(n-1u)*6u,6);
 if(rd32(row,0)!=scope_id||row[4]<1||row[4]>64)return 0;
 uint32_t lo=0,hi=n-1;
 while(lo<hi){uint32_t mid=lo+(hi-lo)/2;if(order(g_mem+base+mid*6u,row)<0)lo=mid+1;else hi=mid;}
 if(lo<n-1u&&!order(g_mem+base+lo*6u,row)){enabled=0;return 0;}
 size_t bytes=(size_t)(n-1u-lo)*6u;
 memmove(g_mem+base+(lo+1u)*6u,g_mem+base+lo*6u,bytes);
 memcpy(g_mem+base+lo*6u,row,6);moved+=bytes;sorts_avoided++;return 1;
}
void intake_preference_sort_end(void)
{
 if(owner)fprintf(stderr,"recomp: intake preference optimization: %llu whole-bank sorts avoided, %llu empty searches avoided, %llu bytes moved; no RNG calls skipped\n",(unsigned long long)sorts_avoided,(unsigned long long)deletes_avoided,(unsigned long long)moved);
 owner=scope_staff=0;enabled=empty_scope=0;
}
