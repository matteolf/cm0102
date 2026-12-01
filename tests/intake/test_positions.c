#include "historical_attributes.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void){
 unsigned char raw[70]={0},resolved[70]={0},out[70];
 raw[0x13]=20;resolved[0x13]=20;resolved[0x19]=20;
 historical_attributes_prepare(out,raw,resolved,30);
 assert(out[0x13]==20&&out[0x17]==0&&out[0x18]==0&&out[0x19]==20);
 raw[0x18]=20;historical_attributes_prepare(out,raw,resolved,30);
 assert(out[0x13]==20&&out[0x17]==0&&out[0x18]==20&&out[0x19]==0);
 raw[0x17]=20;historical_attributes_prepare(out,raw,resolved,30);
 assert(out[0x17]==20&&out[0x18]==20&&out[0x19]==0&&out[0xf]==0&&out[0x1a]==0);
 /* A low-CA teenage source is not the mature legend's final ability. */
 memset(raw,0,sizeof raw);historical_best_put16(raw+5,80);historical_best_put16(raw+7,200);raw[0x1e]=10;
 historical_database_mature(raw,24);
 assert(historical_best_u16(raw+5)==190&&raw[0x1e]>10);
 assert(historical_ability_at_age(80,200,12)<historical_ability_at_age(80,200,20));
 assert(historical_ability_at_age(195,200,24)==195);
 memset(raw,0,sizeof raw);memset(resolved,0,sizeof resolved);
 for(int ca=40;ca<=180;ca+=140){historical_attributes_prepare(out,raw,resolved,ca);
  assert((ca+2*(int8_t)out[0x1e])/10==ca/10);assert(out[0x13]==0);
 }
 puts("PASS native sides retained when missing, explicit lateral and multiple roles retained");
}
