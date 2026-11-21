#ifndef GOLD_HISTORICAL_NAME_VARIANTS_H
#define GOLD_HISTORICAL_NAME_VARIANTS_H
#include <string.h>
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
#endif
