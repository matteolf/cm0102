#ifndef GOLD_CAREER_ENDS_H
#define GOLD_CAREER_ENDS_H
#include <stdio.h>
#include <string.h>
#include "career_ends_data.inc"
/* Names in the game are CP1252. DOB and nation qualify every alias. */
static inline void gold_career_fold(char *out,const char *in)
{
 unsigned n=0;for(const unsigned char *p=(const unsigned char*)in;*p&&n<204;p++){
  unsigned c=*p;if(c>='A'&&c<='Z')c+=32;
  if((c>=0xc0&&c<=0xc5)||(c>=0xe0&&c<=0xe5))c='a';
  else if(c==0xc7||c==0xe7)c='c';
  else if((c>=0xc8&&c<=0xcb)||(c>=0xe8&&c<=0xeb))c='e';
  else if((c>=0xcc&&c<=0xcf)||(c>=0xec&&c<=0xef))c='i';
  else if(c==0xd1||c==0xf1)c='n';
  else if((c>=0xd2&&c<=0xd6)||(c>=0xf2&&c<=0xf6))c='o';
  else if((c>=0xd9&&c<=0xdc)||(c>=0xf9&&c<=0xfc))c='u';
  else if(c==0xdd||c==0xfd||c==0xff||c==0x9f)c='y';
  else if(c==0x8a||c==0x9a)c='s';else if(c==0x8e||c==0x9e)c='z';
  else if(c==0xdf){out[n++]='s';c='s';}
  if((c>='a'&&c<='z')||(c>='0'&&c<='9'))out[n++]=(char)c;
 }out[n]=0;
}
static inline unsigned gold_career_end(const char *first,const char *last,const char *common,unsigned year,unsigned day,const char *nation)
{
 char full[416],country[208],name[208],key[672];snprintf(full,sizeof full,"%s %s",first,last);gold_career_fold(country,nation);
 unsigned result=0;
 for(unsigned alias=0;alias<2;alias++){
  if(alias&&(!common||!*common))break;
  gold_career_fold(name,alias?common:full);snprintf(key,sizeof key,"%s|%u|%u|%s",name,year,day,country);
  size_t lo=0,hi=sizeof gold_career_ends/sizeof *gold_career_ends;
  while(lo<hi){size_t mid=lo+(hi-lo)/2;int c=strcmp(key,gold_career_ends[mid].key);if(c>0)lo=mid+1;else hi=mid;}
  if(lo<sizeof gold_career_ends/sizeof *gold_career_ends&&!strcmp(key,gold_career_ends[lo].key)&&gold_career_ends[lo].end>result)result=gold_career_ends[lo].end;
 }return result;
}
#endif
