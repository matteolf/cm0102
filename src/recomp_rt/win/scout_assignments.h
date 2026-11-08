#ifndef BOSMAN_SCOUT_ASSIGNMENTS_H
#define BOSMAN_SCOUT_ASSIGNMENTS_H
#include <stdint.h>
uint32_t scout_assignment_count(uint32_t club);
uint32_t scout_assignment_staff(uint32_t club,unsigned index);
int scout_assignment_open(uint32_t club,unsigned index);
void scout_assignments_open(uint32_t club);
#endif
