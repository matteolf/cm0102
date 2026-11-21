#ifndef GOLD_INTAKE_ARRIVAL_NEWS_H
#define GOLD_INTAKE_ARRIVAL_NEWS_H
#include <stdint.h>
int intake_arrival_item(uint32_t item);
int intake_arrival_text(uint32_t item,uint32_t text,int full);
void intake_arrival_news(uint32_t staff,uint32_t club,unsigned team,int age,int birthday);
#endif
