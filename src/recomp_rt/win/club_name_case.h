#ifndef GOLD_CLUB_NAME_CASE_H
#define GOLD_CLUB_NAME_CASE_H

#include <stddef.h>
#include <string.h>

/* Club fields are CP1252. Keep the byte count and preserve established
 * mixed-case spellings and punctuation. */
static inline unsigned gold_club_lower(unsigned c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7)) return c + 32;
    switch (c) {
    case 0x8a: return 0x9a;
    case 0x8c: return 0x9c;
    case 0x8e: return 0x9e;
    case 0x9f: return 0xff;
    default: return c;
    }
}

static inline int gold_club_lowercase(unsigned c)
{
    return (c >= 'a' && c <= 'z') || (c >= 0xdf && c <= 0xff && c != 0xf7) ||
           c == 0x9a || c == 0x9c || c == 0x9e;
}

static inline int gold_club_case_word(const unsigned char *word, size_t length,
                                      const char *const *list, size_t count)
{
    for (size_t i = 0; i < count; i++)
        if (strlen(list[i]) == length && !memcmp(word, list[i], length)) return 1;
    return 0;
}

static inline int gold_club_title_case(unsigned char *name, size_t size)
{
    static const char *const acronyms[] = {
        "AC", "ACL", "AD", "AEK", "AFC", "AGF", "AGOVV", "AIK", "APD", "ARL", "AS", "ASD",
        "BFC", "CF", "CGC", "CQS", "CS", "DPMM", "FC", "FK", "GS", "HIFK", "IFK", "NK",
        "PGS", "PT", "RC", "RL", "SB", "SC", "SD", "SK", "SP", "SRL", "SSD", "SSDARL",
        "SSDRL", "SV", "TSV", "UD", "US", "USD", "VSD", "II", "III", "IV"
    };
    static const char *const particles[] = {
        "A", "AL", "DA", "DALLA", "DE", "DEI", "DEL", "DELLA", "DI", "DO", "DOS", "E", "OF"
    };
    size_t length = 0;
    int mixed = 0, changed = 0;
    for (; length < size && name[length]; length++)
        if (gold_club_lowercase(name[length])) mixed = 1;
    if (length == size) return 0;
    /* A dotted legal abbreviation is a single word, not three particles.
     * Preserve byte layout and fix every case variant, including a.S.D. */
    for(size_t i=0;i+4<length;i++){
        if((i&&name[i-1]!=' '&&name[i-1]!='(')||
           gold_club_lower(name[i])!='a'||name[i+1]!='.'||
           gold_club_lower(name[i+2])!='s'||name[i+3]!='.'||
           gold_club_lower(name[i+4])!='d'||
           (i+5<length&&name[i+5]!='.'&&name[i+5]!=' '&&name[i+5]!=')'))continue;
        /* Defer formatting until after the ordinary all-capitals pass. */
        if(mixed){changed|=name[i]!='A'||name[i+2]!='s'||name[i+4]!='d';name[i]='A';name[i+2]='s';name[i+4]='d';}
    }
    if(mixed)return changed;

    int first_word = 1;
    for (size_t start = 0, end; start < length; start = end) {
        end = start + 1;
        if (gold_club_lower(name[start]) == name[start]) continue;
        while (end < length && gold_club_lower(name[end]) != name[end]) end++;
        size_t letters = end - start;
        if (!gold_club_case_word(name + start, letters, acronyms, sizeof acronyms / sizeof *acronyms)) {
            size_t i = start + 1;
            if (!first_word && end < length && gold_club_case_word(name + start, letters, particles,
                                                   sizeof particles / sizeof *particles))
                i = start;
            for (; i < end; i++) {
                name[i] = (unsigned char)gold_club_lower(name[i]);
                changed = 1;
            }
        }
        first_word = 0;
    }
    /* The all-caps pass may have lowered the independent A particle. */
    for(size_t i=0;i+4<length;i++){
        if((i&&name[i-1]!=' '&&name[i-1]!='(')||
           gold_club_lower(name[i])!='a'||name[i+1]!='.'||
           gold_club_lower(name[i+2])!='s'||name[i+3]!='.'||
           gold_club_lower(name[i+4])!='d'||
           (i+5<length&&name[i+5]!='.'&&name[i+5]!=' '&&name[i+5]!=')'))continue;
        changed|=name[i]!='A'||name[i+2]!='s'||name[i+4]!='d';
        name[i]='A';name[i+2]='s';name[i+4]='d';
    }
    return changed;
}

#endif
