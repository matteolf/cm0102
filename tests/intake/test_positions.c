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
 puts("PASS native sides retained when missing, explicit lateral and multiple roles retained");
}
