#include "academy_state.h"
#include <stdlib.h>
#include <string.h>
AcademyYear *academies;
uint32_t academy_count,academy_capacity,academy_stamp;
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void wr32(uint8_t *p,uint32_t at,uint32_t v){for(unsigned i=0;i<4;i++)p[at+i]=(uint8_t)(v>>(i*8));}
static uint32_t crc32_continue(uint32_t c,const uint8_t *p,uint32_t n){while(n--){c^=*p++;for(unsigned i=0;i<8;i++)c=(c>>1)^(0xedb88320u&-(c&1));}return c;}
void academy_reset(void){free(academies);academies=NULL;academy_count=academy_capacity=academy_stamp=0;}
uint32_t academy_tail_size(void){return academy_count?24u+academy_count*16u:0;}
void academy_tail_write(uint8_t *p)
{
 if(!academy_count)return;wr32(p,0,1);wr32(p,4,academy_count);
 for(uint32_t i=0;i<academy_count;i++){wr32(p,8+i*16,academies[i].club);wr32(p,12+i*16,academies[i].year);wr32(p,16+i*16,academies[i].created);wr32(p,20+i*16,academies[i].season);}
 uint32_t n=8+academy_count*16;wr32(p,n,n);wr32(p,n+4,crc32_continue(~0u,p,n)^~0u);memcpy(p+n+8,"GLDACAD1",8);
}
int academy_tail_split(const uint8_t *p,uint32_t n,uint32_t *base)
{
 *base=n;if(n<16||memcmp(p+n-8,"GLDACAD1",8))return 1;uint32_t size=get32(p+n-16);if(size<8||size>n-16)return 0;*base=n-16-size;return (crc32_continue(~0u,p+*base,size)^~0u)==get32(p+n-12);
}
int academy_tail_read(const uint8_t *p,uint32_t n,uint32_t base)
{
 if(base==n){academy_reset();return 1;}if(base>n||n-base<24||get32(p+base)!=1)return 0;
 uint32_t count=get32(p+base+4);if(count>100000u||n-base!=24u+count*16u)return 0;
 AcademyYear *r=count?calloc(count,sizeof *r):NULL;if(count&&!r)return 0;
 for(uint32_t i=0;i<count;i++){const uint8_t *at=p+base+8+i*16;r[i]=(AcademyYear){get32(at),get32(at+4),get32(at+8),get32(at+12)};if(r[i].club==UINT32_MAX||r[i].year<1899||r[i].year>9999||r[i].created>32){free(r);return 0;}for(uint32_t j=0;j<i;j++)if(r[j].club==r[i].club){free(r);return 0;}}
 academy_reset();academies=r;academy_count=academy_capacity=count;return 1;
}
