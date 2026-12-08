#ifndef BOSMAN_HISTORICAL_ATTRIBUTES_H
#define BOSMAN_HISTORICAL_ATTRIBUTES_H
#include <stdint.h>
#include <string.h>
int historical_attribute_relative(unsigned offset);
/* Source profiles may describe a teenage legend rather than his peak. */
int historical_ability_at_age(int source_ca,int potential,int age);
int historical_missing_skill(int current_ability,int potential,int age);
void historical_database_mature(uint8_t database[70],int age);
void historical_ability_pool_prepare(void);
void rt_attribute_audit(const char *stage);
/* Database bytes are absolute 1..20; the running game stores 18 fields relative
 * to CA. Resolved supplies the native regen's lateral positions. */
void historical_attributes_prepare(uint8_t out[70],const uint8_t database[70],
                                   const uint8_t resolved[70],int current_ability,int effective_ability,int missing_skill);

/* Only database-scale values belong here: never compare CA-relative bytes. */
static inline unsigned historical_best_u16(const uint8_t *p){return p[0]|(unsigned)p[1]<<8;}
static inline void historical_best_put16(uint8_t *p,unsigned n){p[0]=(uint8_t)n;p[1]=(uint8_t)(n>>8);}
static inline int historical_potential_rank(int n){return n==-2?175:n==-1?130:n>0&&n<=200?n:0;}
static inline void historical_best_player(uint8_t a[70],const uint8_t b[70])
{
 for(unsigned off=5;off<=13;off+=2){
  int x=(int16_t)historical_best_u16(a+off),y=(int16_t)historical_best_u16(b+off);
  int xr=off==7?historical_potential_rank(x):x,yr=off==7?historical_potential_rank(y):y,limit=off<=7?200:10000;
  if((xr<=0||xr>limit)&&(yr<=0||yr>limit))historical_best_put16(a+off,0);
  else if(yr>0&&yr<=limit&&(xr<=0||xr>limit||yr>xr||(off==7&&yr==xr&&y>x)))historical_best_put16(a+off,(unsigned)y);
 }
 for(unsigned off=15;off<=68;off++){
  int x=(int8_t)a[off],y=(int8_t)b[off],minimum=off<27?0:1;
  if(y<minimum||y>20){if(x<minimum||x>20)a[off]=0;continue;}
  if(x<minimum||x>20||((off==0x25||off==0x2d)?y<x:y>x))a[off]=(uint8_t)y;
 }
}
/* A better CA selects the complete incoming ability profile; PA is the
 * independent maximum across sources. Metadata/identity remain canonical. */
static inline int historical_choose_profile(uint8_t a[70],const uint8_t b[70])
{
 int ca=(int16_t)historical_best_u16(a+5),incoming=(int16_t)historical_best_u16(b+5);
 int pa=(int16_t)historical_best_u16(a+7),newpa=(int16_t)historical_best_u16(b+7);
 int pr=historical_potential_rank(pa),nr=historical_potential_rank(newpa);
 int replace=incoming>0&&incoming<=200&&(ca<=0||ca>200||incoming>ca);
 if(replace)memcpy(a+5,b+5,64);
 if(nr>pr||(nr==pr&&newpa>pa))pa=newpa;
 historical_best_put16(a+7,(unsigned)pa);return replace;
}
static inline void historical_best_personality(uint8_t a[8],const uint8_t b[8])
{
 for(unsigned i=0;i<8;i++){if((a[i]<1||a[i]>20)&&(b[i]<1||b[i]>20))a[i]=0;
  if(b[i]>=1&&b[i]<=20&&
   (a[i]<1||a[i]>20||(i==2?b[i]<a[i]:b[i]>a[i])))a[i]=b[i];}
}
#endif
