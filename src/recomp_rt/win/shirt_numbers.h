#pragma once
#include <stdint.h>
/* Club-wide contract numbers, independent of the 50-row assignment screen. */
int shirt_number_get(uint32_t club,uint32_t person);
int shirt_number_change(uint32_t club,uint32_t person,unsigned number);
