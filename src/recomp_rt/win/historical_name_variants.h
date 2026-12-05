#ifndef GOLD_HISTORICAL_NAME_VARIANTS_H
#define GOLD_HISTORICAL_NAME_VARIANTS_H
#include <string.h>
#include <strings.h>
/* Inputs are already case/accent folded by the caller. Do not use edit
 * distance: a one-letter difference can identify a different real person. */
static void gold_collapse_letters(char *out,const char *in)
{
 char previous=0;while(*in){char c=*in++;if(c!=previous||c<'a'||c>'z')*out++=c;previous=c;}*out=0;
}
static int gold_variant_first_compatible(const char *a,const char *ah,const char *b,const char *bh)
{return *a&&*b&&(!strcmp(a,b)||!strcmp(a,bh)||!strcmp(b,ah));}
static void gold_first_word(char out[52],const char *in)
{unsigned n=0;while(*in==' '||*in=='\t')in++;while(*in&&*in!=' '&&*in!='\t'&&n<51)out[n++]=*in++;out[n]=0;}
/* CP1252 player names. Identity hashes keep their original spelling. */
static inline unsigned gold_expand_ae(char *out,const char *in)
{
 unsigned ligatures=0;
 while(*in){
  unsigned char c=(unsigned char)*in++;
  if(c==0xc6||c==0xe6){*out++='a';*out++='e';ligatures++;}
  else *out++=(char)c;
 }
 *out=0;
 return ligatures;
}
static inline int gold_ae_candidate(const char *name)
{
 for(;*name;name++){
  unsigned char c=(unsigned char)*name;
  if(c==0xc6||c==0xe6||((c=='a'||c=='A')&&(name[1]=='e'||name[1]=='E')))return 1;
 }
 return 0;
}
static inline int gold_ae_nation(const char *nation)
{
 static const char *const nordic[]={"Denmark","Danimarca","Norway","Norvegia","Iceland",
  "Islanda","Faroe Islands","Isole Faroe","Sweden","Svezia","Finland","Finlandia"};
 for(unsigned i=0;i<sizeof nordic/sizeof *nordic;i++)if(!strcasecmp(nation,nordic[i]))return 1;
 return 0;
}
#endif
