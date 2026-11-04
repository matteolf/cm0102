/* Saved masks use stable club/staff IDs; derived ability scores and guest
 * addresses are rebuilt after load. The checksummed footer is stripped before
 * the existing season/caps reader sees its original byte range. */
#include "training_assignments.h"
#include <stdlib.h>
#include <string.h>

typedef struct { uint32_t club,staff; uint8_t mask; } Assignment;
static Assignment *rows;
static size_t count,capacity;
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static uint32_t checksum(const uint8_t *p,uint32_t n){uint32_t h=2166136261u;for(uint32_t i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
void coach_assignment_reset(void){free(rows);rows=NULL;count=capacity=0;}
int coach_assignment_get(uint32_t club,uint32_t staff,uint8_t *mask)
{
    for(size_t i=0;i<count;i++)if(rows[i].club==club && rows[i].staff==staff){*mask=rows[i].mask;return 1;}
    return 0;
}
int coach_assignment_set(uint32_t club,uint32_t staff,uint8_t mask)
{
    if(mask>31 || club==UINT32_MAX || staff==UINT32_MAX)return 0;
    for(size_t i=0;i<count;i++)if(rows[i].club==club && rows[i].staff==staff){rows[i].mask=mask;return 1;}
    if(count==capacity){
        size_t next=capacity?capacity*2:32;
        if(next>SIZE_MAX/sizeof *rows)return 0;
        Assignment *p=realloc(rows,next*sizeof *p);if(!p)return 0;
        rows=p;capacity=next;
    }
    rows[count++]=(Assignment){club,staff,mask};return 1;
}
uint32_t rt_training_coach_part_size(void)
{
    if(count>(UINT32_MAX-20u)/12u)abort();
    return count?4+(uint32_t)count*12:0;
}
void rt_training_coach_part_write(uint8_t *out)
{
    put32(out,(uint32_t)count);
    for(size_t i=0;i<count;i++){
        put32(out+4+i*12,rows[i].club);put32(out+8+i*12,rows[i].staff);put32(out+12+i*12,rows[i].mask);
    }
}
int rt_training_coach_part_read(const uint8_t *in,uint32_t size)
{
    if(size<4)return 0;
    uint32_t n=get32(in);if(n!=(size-4)/12 || (size-4)%12)return 0;
    Assignment *next=n?calloc(n,sizeof *next):NULL;if(n && !next)return 0;
    for(uint32_t i=0;i<n;i++){
        uint32_t club=get32(in+4+i*12),staff=get32(in+8+i*12),mask=get32(in+12+i*12);
        if(club==UINT32_MAX || staff==UINT32_MAX || mask>31){free(next);return 0;}
        for(uint32_t j=0;j<i;j++)if(next[j].club==club && next[j].staff==staff){free(next);return 0;}
        next[i]=(Assignment){club,staff,(uint8_t)mask};
    }
    free(rows);rows=next;count=capacity=n;return 1;
}
uint32_t coach_assignment_tail_size(void){uint32_t n=rt_training_coach_part_size();return n?n+16:0;}
void coach_assignment_tail_write(uint8_t *out)
{
    uint32_t n=rt_training_coach_part_size();if(!n)return;
    rt_training_coach_part_write(out);put32(out+n,n);put32(out+n+4,checksum(out,n));memcpy(out+n+8,"BOSCOACH",8);
}
int coach_assignment_tail_split(const uint8_t *in,uint32_t size,uint32_t *base)
{
    *base=size;
    if(size<16 || memcmp(in+size-8,"BOSCOACH",8))return 1;
    uint32_t n=get32(in+size-16);if(n>size-16 || n<4)return 0;
    uint32_t at=size-16-n;if(checksum(in+at,n)!=get32(in+size-12))return 0;
    *base=at;return 1;
}
int coach_assignment_tail_read(const uint8_t *in,uint32_t size,uint32_t base)
{
    return base==size || (base<size && size-base>=16 && rt_training_coach_part_read(in+base,size-base-16));
}
