#ifndef GOLD_HISTORICAL_PERSON_FIXES_H
#define GOLD_HISTORICAL_PERSON_FIXES_H
#include <stdint.h>
#include <string.h>
static int gold_ascii_equal(const char *a,const char *b)
{for(;*a&&*b;a++,b++){unsigned x=(unsigned char)*a,y=(unsigned char)*b;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return 0;}return !*a&&!*b;}
static int gold_messi_label(const char *first,const char *last,unsigned born,unsigned day)
{return born==1987&&day==174&&gold_ascii_equal(last,"Messi")&&(gold_ascii_equal(first,"Leo")||gold_ascii_equal(first,"Lionel"));}
static int gold_messi_record(const uint8_t *r)
{return gold_messi_label((const char*)r+32,(const char*)r+84,r[188]+256u*r[189],r[190]+256u*r[191])&&!r[192]&&!r[193]&&!r[194]&&!r[195]&&gold_ascii_equal((const char*)r+300,"Argentina");}
/* User-confirmed display/initial-club correction. Runtime keeps the source
 * identity bytes; the importer coalesces known spellings to the legacy key. */
static int gold_historical_person_fix(uint8_t *r)
{
 if(!gold_messi_record(r))return 0;int changed=0;
 if(strcmp((char*)r+32,"Lionel")){memset(r+32,0,52);strcpy((char*)r+32,"Lionel");changed=1;}
 if(strcmp((char*)r+136,"Lionel Messi")){memset(r+136,0,52);strcpy((char*)r+136,"Lionel Messi");changed=1;}
 const char *club=(char*)r+196,*nation=(char*)r+248;
 if(!(r[430]=='F'&&r[431]=='A')&&(gold_ascii_equal(nation,"Spain")||gold_ascii_equal(nation,"Spagna"))&&
   (gold_ascii_equal(club,"F.C. Barcelona C")||gold_ascii_equal(club,"F.C. Barcelona B")||gold_ascii_equal(club,"F.C. Barcellona")||gold_ascii_equal(club,"F.C. Barcellona C")||gold_ascii_equal(club,"F.C. Barcellona B"))){
  memset(r+196,0,104);strcpy((char*)r+196,"F.C. Barcelona");strcpy((char*)r+248,"Spain");changed=1;
 }
 return changed;
}
static const uint8_t gold_messi_identity[32]={0xb9,0x98,0x37,0x36,0xeb,0xab,0x73,0x81,0x1e,0x2b,0x8d,0x45,0x1c,0xcf,0x82,0xee,0x89,0x6d,0xf5,0x26,0x7a,0x17,0xfd,0x9a,0x9f,0xd0,0x43,0x70,0x16,0xb8,0x0c,0xe8};
#endif
