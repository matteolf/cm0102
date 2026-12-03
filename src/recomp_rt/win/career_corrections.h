#ifndef GOLD_CAREER_CORRECTIONS_H
#define GOLD_CAREER_CORRECTIONS_H
#include <string.h>

/* AC Milan academy, sporting season 2015/16. Match the shipped interval so
 * corrections elsewhere in a user's career file are preserved. */
static inline int career_camarda_legacy_row(const char *const fields[8])
{
    return !strcmp(fields[0], "Francesco Camarda") &&
           !strcmp(fields[1], "2008") && !strcmp(fields[2], "69") &&
           !strcmp(fields[3], "Italy") && !strcmp(fields[4], "20230701") &&
           !strcmp(fields[5], "99991231") &&
           (!strcmp(fields[6], "AC Milan") || !strcmp(fields[6], "Milan")) &&
           !strcmp(fields[7], "Italy");
}
#define CAMARDA_ACADEMY_START "20150701"
#endif
