#include "rt.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

Cpu cpu; Fpu fpu; uint8_t *g_mem; int rt_unwinding;
void original_sort(void);void patched_sort(void);
void stop_sort(void) {}
static uint32_t random_state=917,ids[8192],expected_ids[8192];
static uint32_t next(void){random_state=random_state*1664525u+1013904223u;return random_state;}
#define CLUBS 0x200000u
#define TABLE 0x160000u
#define STACK 0x180000u
static void prepare(unsigned n,unsigned distribution)
{
    cpu=(Cpu){next(),next(),next(),next(),STACK,next(),next(),n,0};
    for(unsigned i=0;i<64;i++)g_mem[STACK+i]=(uint8_t)next();
    wr32(g_mem,STACK+0x1c,n);wr32(g_mem,STACK+0x20,TABLE);wr32(g_mem,STACK+0x14,0x190000);
    wr32(g_mem,0xae23b4,CLUBS);wr32(g_mem,0xae235c,n+16);
    for(unsigned i=0;i<n;i++){
        int rep=distribution==0?(int)(next()%7):distribution==1?(int)i:
            distribution==2?(int)(n-i):distribution==3?5000:(int16_t)next();
        wr16(g_mem,CLUBS+i*0x245+0x80,(uint16_t)rep);ids[i]=i;
    }
    if(distribution==0 || distribution==4)for(unsigned i=n;i>1;i--){
        unsigned j=next()%i;uint32_t t=ids[i-1];ids[i-1]=ids[j];ids[j]=t;
    }
    memcpy(g_mem+TABLE,ids,4*n);
}
int main(void)
{
    g_mem=calloc(1,16*1024*1024);assert(g_mem);
    const unsigned counts[]={0,1,2,3,4,15,16,17,63,128,513,1024};
    unsigned cases=0;
    for(unsigned distribution=0;distribution<5;distribution++)for(unsigned k=0;k<sizeof counts/sizeof *counts;k++){
        unsigned n=counts[k];prepare(n,distribution);Cpu before=cpu;
        uint8_t stack_before[64],stack_after[64];memcpy(stack_before,g_mem+STACK,64);
        original_sort();Cpu expected=cpu;memcpy(expected_ids,g_mem+TABLE,n*4);memcpy(stack_after,g_mem+STACK,64);
        cpu=before;memcpy(g_mem+TABLE,ids,n*4);memcpy(g_mem+STACK,stack_before,64);
        patched_sort();
        if(memcmp(&cpu,&expected,sizeof cpu)) {
            fprintf(stderr,"different CPU n=%u distribution=%u\n",n,distribution);
            for(unsigned r=0;r<sizeof cpu/4;r++)fprintf(stderr,"reg %u: got=%08x expected=%08x\n",r,((uint32_t*)&cpu)[r],((uint32_t*)&expected)[r]);
            return 1;
        }
        assert(!memcmp(g_mem+STACK,stack_after,64));
        assert(!memcmp(g_mem+TABLE,expected_ids,n*4));cases++;
    }
    prepare(6000,0);Cpu before=cpu;uint8_t stack[64];memcpy(stack,g_mem+STACK,64);
    clock_t start=clock();original_sort();double slow=(double)(clock()-start)/CLOCKS_PER_SEC;
    memcpy(expected_ids,g_mem+TABLE,24000);cpu=before;memcpy(g_mem+TABLE,ids,24000);memcpy(g_mem+STACK,stack,64);
    start=clock();patched_sort();double fast=(double)(clock()-start)/CLOCKS_PER_SEC;
    assert(!memcmp(g_mem+TABLE,expected_ids,24000));
    printf("season sort: %u differential cases equal (CPU, stack, IDs, equal reputations); 6000 clubs original %.3fs fast %.3fs\n",cases,slow,fast);
    free(g_mem);return 0;
}
