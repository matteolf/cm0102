#ifndef GOLD_START_DATE_H
#define GOLD_START_DATE_H
#include <stddef.h>
#include <stdint.h>
typedef struct { int year, month, day; } StartDate;
int start_date_days(int year,int month);
/* Calendar year of the selected season, through 30 June of its second year. */
int start_date_valid(int season,const StartDate *date);
int start_date_read(int season,StartDate *date);
int start_date_save(int season,const StartDate *date);
void start_date_text(int season,char *text,size_t room);
void start_date_screen_open(int season);
void rt_start_date_apply(uint32_t copy);
#endif
