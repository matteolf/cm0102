#include "historical_legends.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 assert(gold_career_end("Pierino","Prati","",1946,346,"Italy")==1981);
 assert(!gold_career_end("Other","Prati","",1946,346,"Italy"));
 assert(!gold_career_end("Pierino","Prati","",1947,346,"Italy"));
 assert(!gold_career_end("Pierino","Prati","",1946,346,"France"));
 uint8_t r[432]={0};strcpy((char*)r+32,"Pierino");strcpy((char*)r+84,"Prati");strcpy((char*)r+300,"Italy");
 r[188]=1946&255;r[189]=1946>>8;r[190]=346&255;r[191]=346>>8;
 /* A stale later ZIP observation cannot extend a completed playing career. */
 r[430]=1998&255;r[431]=1998>>8;
 assert(!gold_legend_retired_before(r,1981)&&gold_legend_retired_before(r,1982)&&gold_legend_retired_before(r,1989));
 puts("PASS closed biography careers, exact DOB/nation identity, Prati retirement and stale source admission");
}
