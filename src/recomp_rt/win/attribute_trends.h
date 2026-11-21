#pragma once
#include <stdint.h>
void attribute_trends_begin(uint32_t staff);
void attribute_trends_select(unsigned attribute);
void attribute_trends_label(uint32_t widget);
void attribute_trends_draw(uint32_t widget);

void attribute_trends_reset(void);
void attribute_trends_day(void);
uint32_t attribute_trends_tail_size(void);
void attribute_trends_tail_write(uint8_t *out);
int attribute_trends_tail_split(const uint8_t *in,uint32_t n,uint32_t *base);
int attribute_trends_tail_read(const uint8_t *in,uint32_t n,uint32_t base);
