#ifndef GOLD_START_DATE_H
#define GOLD_START_DATE_H
#include <stddef.h>
#include <stdint.h>
#define START_DATE_YEAR_FIRST 1900
typedef struct { int year, month, day; } StartDate;
int start_date_preferred_year(int fallback);
int start_date_absolute_year(void);
int start_date_before_june(int season);
int rt_uefa_initial_year(int original);
int start_date_save_auto(int year);
int start_date_days(int year,int month);
/* Calendar year of the selected season only; extended run-up is unsupported. */
int start_date_valid(int season,const StartDate *date);
int start_date_read(int season,StartDate *date);
int start_date_save(int season,const StartDate *date);
void start_date_text(int season,char *text,size_t room);
void start_date_screen_open(int season);
void start_date_screen_confirm(int season);
int start_date_take_confirmation(void);
void rt_start_date_apply(uint32_t copy);
#endif
