#include "intake_ledger.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void identity(uint8_t id[32],unsigned i){memset(id,0,32);id[0]=(uint8_t)(i>>24);id[1]=(uint8_t)(i>>16);id[2]=(uint8_t)(i>>8);id[3]=(uint8_t)i;id[31]=1;}
static void put32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static uint32_t hash(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
static void resign(uint8_t *p,uint32_t n){put32(p+n-12,hash(p,n-16));}
int main(void)
{
 uint8_t id[32];uint32_t staff,base;
 assert(!intake_ledger_count() && !intake_ledger_tail_size());
 assert(intake_ledger_reserve(10000));
 for(unsigned i=10000;i;i--){identity(id,i);assert(intake_ledger_record(id,i-1));}
 assert(intake_ledger_count()==10000);
 for(unsigned i=1;i<=10000;i++){identity(id,i);assert(intake_ledger_find(id,&staff) && staff==i-1);}
 identity(id,13);assert(intake_ledger_record(id,12));assert(!intake_ledger_record(id,42));
 assert(intake_ledger_count()==10000);
 identity(id,10001);assert(!intake_ledger_record(id,UINT32_MAX));
 memset(id,0,32);assert(!intake_ledger_record(id,1));
 assert(!intake_ledger_reserve(UINT32_MAX));
 intake_ledger_backfill_start();
 assert(intake_ledger_backfill_take(&staff)&&staff==0);
 intake_ledger_backfill_complete();
 assert(intake_ledger_backfill_take(&staff)&&staff==1);
 uint32_t n=intake_ledger_tail_size();uint8_t *data=malloc(n+13),*out=malloc(n),*copy=malloc(n);assert(data && out && copy);
 memset(data,0xa7,n+13);intake_ledger_tail_write(data);for(unsigned i=0;i<13;i++)assert(data[n+i]==0xa7);
 assert(intake_ledger_tail_split(data,n,&base) && base==0);
 intake_ledger_reset();assert(intake_ledger_tail_read(data,n,base) && intake_ledger_count()==10000);
 assert(intake_ledger_backfill_take(&staff)&&staff==1);
 intake_ledger_tail_write(out);assert(!memcmp(data,out,n));
 intake_ledger_backfill_complete();
 /* A recycled staff slot does not erase a historical identity. */
 identity(id,10001);assert(intake_ledger_record(id,12));identity(id,13);assert(intake_ledger_find(id,&staff) && staff==12);
 intake_ledger_reset();assert(intake_ledger_tail_read(data,n,0));
 memcpy(copy,data,n);copy[20]^=1;assert(!intake_ledger_tail_split(copy,n,&base));
 memcpy(copy,data,n);put32(copy+n-16,UINT32_MAX);assert(!intake_ledger_tail_split(copy,n,&base));
 memcpy(copy,data,n);put32(copy,3);resign(copy,n);assert(!intake_ledger_tail_read(copy,n,0));
 memcpy(copy,data,n);put32(copy+4,10001);resign(copy,n);assert(!intake_ledger_tail_read(copy,n,0));
 memcpy(copy,data,n);memcpy(copy+20+36,copy+20,32);resign(copy,n);assert(!intake_ledger_tail_read(copy,n,0));
 memcpy(copy,data,n);put32(copy+52,UINT32_MAX);resign(copy,n);assert(!intake_ledger_tail_read(copy,n,0));
 memcpy(copy,data,n);memset(copy+20,0,32);resign(copy,n);assert(!intake_ledger_tail_read(copy,n,0));
 assert(intake_ledger_count()==10000); /* failed parse is transactional */
 uint8_t legacy[24]={0};put32(legacy,1);put32(legacy+8,8);memcpy(legacy+16,"BOSINTAK",8);resign(legacy,sizeof legacy);
 assert(intake_ledger_tail_split(legacy,sizeof legacy,&base) && base==0);
 assert(intake_ledger_tail_read(legacy,sizeof legacy,base) && !intake_ledger_count());
 intake_ledger_backfill_start();
 assert(intake_ledger_backfill_take(&staff)&&staff==0);
 free(data);free(out);free(copy);intake_ledger_reset();puts("PASS: historical intake ledger");return 0;
}
