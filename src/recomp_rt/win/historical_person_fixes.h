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
static int gold_barcelona_club(const uint8_t *r)
{
 const char *club=(const char*)r+196,*nation=(const char*)r+248;
 if(r[430]=='F'&&r[431]=='A')return 0;
 return (gold_ascii_equal(nation,"Spain")||gold_ascii_equal(nation,"Spagna"))&&
  (gold_ascii_equal(club,"F.C. Barcelona")||gold_ascii_equal(club,"F.C. Barcelona B")||gold_ascii_equal(club,"F.C. Barcelona C")||gold_ascii_equal(club,"F.C. Barcelona Reserves")||gold_ascii_equal(club,"F.C. Barcellona")||gold_ascii_equal(club,"F.C. Barcellona B")||gold_ascii_equal(club,"F.C. Barcellona C"));
}
/* Legal and common forms verified against FC Barcelona's player record. */
static int gold_lamine_record(const uint8_t *r)
{
 return r[188]+256u*r[189]==2007&&r[190]+256u*r[191]==193&&
 !r[192]&&!r[193]&&!r[194]&&!r[195]&&gold_ascii_equal((const char*)r+300,"Spain")&&
 ((gold_ascii_equal((const char*)r+32,"Lamine")&&gold_ascii_equal((const char*)r+84,"Yamal"))||
 (gold_ascii_equal((const char*)r+32,"Lamine Yamal")&&gold_ascii_equal((const char*)r+84,"Nasraoui Ebana")));
}
/* Legal-name partition and nickname verified by COB and Sao Paulo FC. */
static int gold_pato_record(const uint8_t *r)
{
 return r[188]+256u*r[189]==1989&&r[190]+256u*r[191]==244&&
 !r[192]&&!r[193]&&!r[194]&&!r[195]&&gold_ascii_equal((const char*)r+300,"Brazil")&&
 ((gold_ascii_equal((const char*)r+32,"Alexandre")&&gold_ascii_equal((const char*)r+84,"Rodrigues da Silva"))||
 (gold_ascii_equal((const char*)r+32,"Alexandre Rodrigues")&&gold_ascii_equal((const char*)r+84,"da Silva")));
}
/* User-confirmed display/initial-club correction. Runtime keeps the source
 * identity bytes; the importer coalesces known spellings to the legacy key. */
static int gold_historical_person_fix(uint8_t *r)
{
 int changed=0;unsigned year=r[188]+256u*r[189],day=r[190]+256u*r[191];
 /* Verified source aliases: birth date and nationality are mandatory. */
 if(!r[192]&&!r[193]&&!r[194]&&!r[195]&&year==1983&&day==356&&gold_ascii_equal((char*)r+84,"Sarr")&&gold_ascii_equal((char*)r+300,"Senegal")&&
   (gold_ascii_equal((char*)r+32,"Mohamed")||gold_ascii_equal((char*)r+32,"Mohamed Adama")||gold_ascii_equal((char*)r+32,"Mohamud")||gold_ascii_equal((char*)r+32,"Adama Mohamud"))){
  if(strcmp((char*)r+32,"Mohamed")){memset(r+32,0,52);strcpy((char*)r+32,"Mohamed");changed=1;}
  if(gold_ascii_equal((char*)r+136,"Mohamud Sarr")||gold_ascii_equal((char*)r+136,"Mohamed Adama Sarr")||gold_ascii_equal((char*)r+136,"Adama Mohamud Sarr")){memset(r+136,0,52);strcpy((char*)r+136,"Mohamed Sarr");changed=1;}
 }
 if(!r[192]&&!r[193]&&!r[194]&&!r[195]&&year==1986&&day==284&&gold_ascii_equal((char*)r+32,"Lino")&&(gold_ascii_equal((char*)r+84,"Marzoratti")||gold_ascii_equal((char*)r+84,"Marzorati"))&&gold_ascii_equal((char*)r+300,"Italy")){
  if(strcmp((char*)r+84,"Marzorati")){memset(r+84,0,52);strcpy((char*)r+84,"Marzorati");changed=1;}
  if(gold_ascii_equal((char*)r+136,"Lino Marzoratti")){memset(r+136,0,52);strcpy((char*)r+136,"Lino Marzorati");changed=1;}
 }
 if(gold_pato_record(r)){
  if(strcmp((char*)r+32,"Alexandre")||strcmp((char*)r+84,"Rodrigues da Silva")||strcmp((char*)r+136,"Alexandre Pato")){
   memset(r+32,0,156);strcpy((char*)r+32,"Alexandre");strcpy((char*)r+84,"Rodrigues da Silva");strcpy((char*)r+136,"Alexandre Pato");changed=1;
  }
  /* Explicit user choice: intake's initial club, never a live transfer. */
  if(strcmp((char*)r+196,"Sport Club Internacional")||strcmp((char*)r+248,"Brazil")||(r[430]=='F'&&r[431]=='A')){
   memset(r+196,0,104);strcpy((char*)r+196,"Sport Club Internacional");strcpy((char*)r+248,"Brazil");if(r[430]=='F'&&r[431]=='A')r[430]=r[431]=0;changed=1;
  }
 }
 if(gold_lamine_record(r)){
  if(strcmp((char*)r+32,"Lamine Yamal")||strcmp((char*)r+84,"Nasraoui Ebana")||strcmp((char*)r+136,"Lamine Yamal")){
   memset(r+32,0,156);strcpy((char*)r+32,"Lamine Yamal");strcpy((char*)r+84,"Nasraoui Ebana");strcpy((char*)r+136,"Lamine Yamal");changed=1;
  }
 }
 if(gold_barcelona_club(r)&&(strcmp((char*)r+196,"F.C. Barcelona")||strcmp((char*)r+248,"Spain"))){
  memset(r+196,0,104);strcpy((char*)r+196,"F.C. Barcelona");strcpy((char*)r+248,"Spain");changed=1;
 }
 if(!gold_messi_record(r))return changed;
 if(strcmp((char*)r+32,"Lionel")){memset(r+32,0,52);strcpy((char*)r+32,"Lionel");changed=1;}
 if(strcmp((char*)r+136,"Lionel Messi")){memset(r+136,0,52);strcpy((char*)r+136,"Lionel Messi");changed=1;}
 return changed;
}
static const uint8_t gold_messi_identity[32]={0xb9,0x98,0x37,0x36,0xeb,0xab,0x73,0x81,0x1e,0x2b,0x8d,0x45,0x1c,0xcf,0x82,0xee,0x89,0x6d,0xf5,0x26,0x7a,0x17,0xfd,0x9a,0x9f,0xd0,0x43,0x70,0x16,0xb8,0x0c,0xe8};
#endif
