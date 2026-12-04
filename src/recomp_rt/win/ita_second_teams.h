#ifndef RECOMP_ITA_SECOND_TEAMS_H
#define RECOMP_ITA_SECOND_TEAMS_H

#include <string.h>

/* First senior edition and group per season from that edition through 2026/27.
 * An unlisted later start uses the last documented composition. */
typedef struct {
    const char *parent, *parent_short, *reserve, *alternate, *name;
    int debut;
    const char *groups;
} ItaSecondTeam;

static const ItaSecondTeam ita_second_teams[] = {
    {"Juventus", "Juventus", "Juventus Riserve", "Juventus U23", "Juventus Next Gen", 2018, "AAAAABCBA"},
    {"Atalanta", "Atalanta", "Atalanta Riserve", "Atalanta Under 23", "Atalanta U23", 2023, "AACB"},
    {"AC Milan", "Milan", "Milan Riserve", "Milan U23", "Milan Futuro", 2024, "BDD"},
    {"Internazionale", "Inter", "Inter Riserve", "Inter Under 23", "Inter U23", 2025, "AC"},
};

static inline int ita_second_team_dormant(const char *name)
{
    for (size_t i = 0; i < sizeof ita_second_teams / sizeof *ita_second_teams; i++)
        if (!strcmp(name, ita_second_teams[i].reserve)) return 1;
    return 0;
}

#endif
