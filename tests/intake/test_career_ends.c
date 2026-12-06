#include "historical_legends.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 assert(gold_career_end("Pierino","Prati","",1946,346,"Italy")==1981);
 assert(!gold_career_end("Other","Prati","",1946,346,"Italy"));
 assert(!gold_career_end("Pierino","Prati","",1947,346,"Italy"));
 assert(!gold_career_end("Pierino","Prati","",1946,346,"France"));
 assert(gold_career_end("Adolph","Bachmann","",1890,143,"Switzerland")==1912);
 uint8_t r[432]={0};strcpy((char*)r+32,"Pierino");strcpy((char*)r+84,"Prati");strcpy((char*)r+300,"Italy");
 r[188]=1946&255;r[189]=1946>>8;r[190]=346&255;r[191]=346>>8;
 /* A stale later ZIP observation cannot extend a completed playing career. */
 r[430]=1998&255;r[431]=1998>>8;
 assert(!gold_legend_retired_before(r,1981)&&gold_legend_retired_before(r,1982)&&gold_legend_retired_before(r,1989));
 memset(r,0,sizeof r);strcpy((char*)r+32,"Recorded");strcpy((char*)r+84,"Career");strcpy((char*)r+300,"Italy");
 r[188]=1875&255;r[189]=1875>>8;r[430]=1912&255;r[431]=1912>>8;
 assert(!gold_legend_retired_before(r,1912));assert(gold_legend_retired_before(r,1913));
 /* Last documented playing year also bounds new admission, not saved retirement. */
 r[431]|=0x80;assert(!gold_legend_retired_before(r,1912)&&gold_legend_retired_before(r,1913));
 r[430]=0;r[431]=0;assert(!gold_legend_retired_before(r,2000));
 memset(r,0,sizeof r);strcpy((char*)r+32,"Wael");strcpy((char*)r+84,"Reyad");strcpy((char*)r+300,"Egypt");
 r[188]=1982&255;r[189]=1982>>8;r[190]=213;
 assert(!gold_legend_retired_before(r,2011)&&gold_legend_retired_before(r,2022));
 assert(gold_career_end("Wael","Riad","",1982,213,"Egypt")==2011);
 assert(!gold_career_end("Wael","Reyad","",1982,214,"Egypt"));
 const struct { const char *first, *last; unsigned year, day, end; } greek[] = {
  {"Dionysis","Chiotis",1977,154,2017}, {"Antonis","Voulgaris",1982,98,2013},
  {"Alexandros","Papadopoulos",1985,16,2013}, {"Tasos","Skalidis",1982,19,2018},
  {"Anestis","Anastasiadis",1983,20,2021}, {"Giannis","Kalogeras",1983,73,2020},
  {"Dimos","Charisteas",1983,198,2011}, {"Lambros","Honos",1983,46,2019}
 };
 for(unsigned i=0;i<sizeof greek/sizeof *greek;i++)
  assert(gold_career_end(greek[i].first,greek[i].last,"",greek[i].year,greek[i].day,"Greece")==greek[i].end);
 assert(!gold_career_end("Alexandros","Papadopoulos","",1997,60,"Greece"));
 assert(!gold_career_end("Antonis","Voulgaris","",1980,95,"Greece"));
 assert(!gold_career_end("Giannis","Kalogeris","",1983,171,"Greece"));
 assert(!gold_career_end("Christos","Perros","",1985,302,"Greece"));
 puts("PASS closed biography careers, exact DOB/nation identity, Prati retirement and stale source admission");
}
