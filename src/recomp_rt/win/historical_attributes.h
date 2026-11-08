#ifndef BOSMAN_HISTORICAL_ATTRIBUTES_H
#define BOSMAN_HISTORICAL_ATTRIBUTES_H
#include <stdint.h>
int historical_attribute_relative(unsigned offset);
void rt_attribute_audit(const char *stage);
/* Database bytes are absolute 1..20; the running game stores 18 fields relative
 * to CA. Resolved contains the original regen's displayed absolute values. */
void historical_attributes_prepare(uint8_t out[70],const uint8_t database[70],
                                   const uint8_t resolved[70],int current_ability);
#endif
