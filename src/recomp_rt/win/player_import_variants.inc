/* Conservative, indexed spelling matching. This runs only while preparing an
 * import generation, never on a live career or on opening the import window. */
#include "historical_name_variants.h"
typedef struct {uint8_t key[32];uint32_t index;} VariantIndex;
typedef struct {uint8_t old_key[32],new_key[32];} VariantRedirect;
static int remove_renamed_profiles(Catalog *c)
{
 VariantIndex *index=malloc((size_t)(c->ni?c->ni:1)*sizeof *index);if(!index)return 0;uint32_t n=0;
 static const uint8_t zero[32];
 for(uint32_t i=0;i<c->ni;i++){
  ImportIssue *v=c->issues+i;
  if(u32(v->state)==1&&memcmp(v->original.b,zero,32)&&memcmp(v->original.b,v->corrected.b,32)){memcpy(index[n].key,v->original.b,32);index[n++].index=i;}
 }
 qsort(index,n,sizeof *index,person_cmp);uint32_t out=0;
 for(uint32_t i=0;i<c->n;i++){
  VariantIndex *found=n?bsearch(c->p[i].b,index,n,sizeof *index,person_cmp):NULL;
  if(found){Person *original=&c->issues[found->index].original;if(!memcmp(c->p[i].b+188,original->b+188,4)&&same_text(c->p[i].b+300,original->b+300))continue;}
  c->p[out++]=c->p[i];
 }
 c->n=out;free(index);return 1;
}
static void variant_names(const Person *p,char first[208],char head[208],char last[208])
{
 char word[52],folded[208];gold_first_word(word,(char*)p->b+32);
 normalized(folded,p->b+32);gold_collapse_letters(first,folded);
 normalized(folded,(uint8_t*)word);gold_collapse_letters(head,folded);
 normalized(folded,p->b+84);gold_collapse_letters(last,folded);
}
static int variant_signature(const Person *p,uint8_t out[32])
{
 if((u32(p->b+444)&REVIEW)||!usable_birth(p)||!p->b[196]||!p->b[248]||!p->b[300])return 0;
 char first[208],head[208],last[208],clubname[208],country[208],nation[208];
 variant_names(p,first,head,last);if(strlen(head)<3||strlen(last)<3)return 0;
 normalized(clubname,p->b+196);normalized(country,p->b+248);normalized(nation,p->b+300);
 SeasonsSha sha;seasons_sha_init(&sha);seasons_sha_update(&sha,p->b+188,4);
 const char *parts[]={head,last,clubname,country,nation};
 for(unsigned i=0;i<5;i++)seasons_sha_update(&sha,parts[i],strlen(parts[i])+1);
 hex_digest(&sha,out);return 1;
}
static int consolidate_variants(Catalog *c)
{
 VariantIndex *index=malloc((size_t)(c->n?c->n:1)*sizeof *index);
 VariantRedirect *redirect=malloc((size_t)(c->n?c->n:1)*sizeof *redirect);
 uint8_t *protected_keys=malloc((size_t)(c->ni?c->ni:1)*32);
 if(!index||!redirect||!protected_keys){free(index);free(redirect);free(protected_keys);return 0;}
 uint32_t protected_count=0,n=0,nr=0;
 /* Accepted edits and exclusions are user decisions, not fuzzy-match input. */
 for(uint32_t i=0;i<c->ni;i++){unsigned state=u32(c->issues[i].state);if(state==1||state==2||state==4)memcpy(protected_keys+32*protected_count++,c->issues[i].corrected.b,32);}
 qsort(protected_keys,protected_count,32,person_cmp);
 for(uint32_t i=0;i<c->n;i++)if(variant_signature(c->p+i,index[n].key))index[n++].index=i;
 qsort(index,n,sizeof *index,person_cmp);
 for(uint32_t start=0;start<n;){
  uint32_t end=start+1;while(end<n&&!memcmp(index[start].key,index[end].key,32))end++;
  if(end-start>1&&end-start<=32){
   int compatible=1;uint32_t chosen=index[start].index;
   for(uint32_t i=start;i<end&&compatible;i++){
    Person *a=c->p+index[i].index;
    if(protected_count&&bsearch(a->b,protected_keys,protected_count,32,person_cmp)){compatible=0;break;}
    size_t length=strlen((char*)a->b+32)+strlen((char*)a->b+84),best=strlen((char*)c->p[chosen].b+32)+strlen((char*)c->p[chosen].b+84);
    if(length<best||(length==best&&memcmp(a->b,c->p[chosen].b,32)<0))chosen=index[i].index;
    char af[208],ah[208],al[208];variant_names(a,af,ah,al);
    /* Pairwise agreement avoids merging John Paul and John Peter through an
     * intermediate John. Large/ambiguous groups are left entirely untouched. */
    for(uint32_t j=start;j<i;j++){char bf[208],bh[208],bl[208];variant_names(c->p+index[j].index,bf,bh,bl);if(!gold_variant_first_compatible(af,ah,bf,bh)){compatible=0;break;}}
   }
   if(compatible)for(uint32_t i=start;i<end;i++){
    Person *p=c->p+index[i].index;if(!memcmp(p->b,c->p[chosen].b,32))continue;
    memcpy(redirect[nr].old_key,p->b,32);memcpy(redirect[nr++].new_key,c->p[chosen].b,32);
    memcpy(p->b,c->p[chosen].b,32);
    /* All sources use one display spelling; merge_person still selects a whole
     * best-CA profile rather than manufacturing attributes across sources. */
    memcpy(p->b+32,c->p[chosen].b+32,104);
   }
  }
  start=end;
 }
 qsort(redirect,nr,sizeof *redirect,person_cmp);
 for(uint32_t i=0;i<c->ni;i++){
  ImportIssue *v=c->issues+i;unsigned state=u32(v->state);if(state==1||state==2||state==4)continue;
  VariantRedirect *r=nr?bsearch(v->corrected.b,redirect,nr,sizeof *redirect,person_cmp):NULL;
  if(r)memcpy(v->corrected.b,r->new_key,32);
 }
 if(nr)fprintf(stderr,"recomp: identity variants consolidated: %u; raw source IDs and snapshots retained\n",nr);
 free(index);free(redirect);free(protected_keys);return 1;
}

/* Unlike fuzzy variants, a known transliteration uses both complete names
 * and can refer to the same player across different clubs or source years. */
static int ae_signature(const Person *p,uint8_t out[32])
{
 const char *first=(const char*)p->b+32,*last=(const char*)p->b+84,*nation=(const char*)p->b+300;
 if(!*first||!*last||u32(p->b+192)||!usable_birth(p)||!gold_ae_nation(nation)||
    (!gold_ae_candidate(first)&&!gold_ae_candidate(last)))return 0;
 char expanded[104],a[208],b[208],country[208];
 unsigned ligatures=gold_expand_ae(expanded,first);normalized(a,(uint8_t*)expanded);
 ligatures+=gold_expand_ae(expanded,last);normalized(b,(uint8_t*)expanded);
 normalized(country,p->b+300);
 SeasonsSha sha;seasons_sha_init(&sha);seasons_sha_update(&sha,p->b+188,4);
 const char *parts[]={a,b,country};
 for(unsigned i=0;i<3;i++)seasons_sha_update(&sha,parts[i],strlen(parts[i])+1);
 hex_digest(&sha,out);
 return ligatures?2:1;
}

static int ae_club_correction(const ImportIssue *v)
{return u32(v->state)==1&&!strcmp((const char*)v->reason,"CLUB_AMBIGUOUS");}

static int consolidate_ae_profiles(Catalog *c,uint32_t *removed)
{
 /* Reuse the variant index for explicit decisions as well. A decision about
  * either spelling makes the entire pair ineligible for automatic merging. */
 size_t capacity=(size_t)c->n+c->ni;
 VariantIndex *index=malloc((capacity?capacity:1)*sizeof *index);
 VariantIndex *redirect=malloc((c->n?c->n:1)*sizeof *redirect);
 uint8_t *drop=calloc(c->n?c->n:1,1);
 if(!index||!redirect||!drop){free(index);free(redirect);free(drop);return 0;}
 uint32_t n=0,nr=0;
 for(uint32_t i=0;i<c->n;i++)if(ae_signature(c->p+i,index[n].key))index[n++].index=i;
 for(uint32_t i=0;i<c->ni;i++){
  ImportIssue *v=c->issues+i;unsigned state=u32(v->state);
  if((state==1||state==2||state==4)&&!ae_club_correction(v)&&ae_signature(&v->corrected,index[n].key))index[n++].index=UINT32_MAX;
 }
 qsort(index,n,sizeof *index,person_cmp);
 for(uint32_t start=0,end;start<n;start=end){
  end=start+1;while(end<n&&!memcmp(index[start].key,index[end].key,32))end++;
  if(end-start!=2||index[start].index==UINT32_MAX||index[start+1].index==UINT32_MAX)continue;
  uint32_t a=index[start].index,b=index[start+1].index;uint8_t key[32];
  int x=ae_signature(c->p+a,key),y=ae_signature(c->p+b,key);
  if(x==y)continue;
  if(y>x){uint32_t t=a;a=b;b=t;}
  Person *keep=c->p+a,*other=c->p+b;
  if((u32(keep->b+444)|u32(other->b+444))&REVIEW)continue;
  Person spelling=*keep,source=*other;
  memcpy(source.b,spelling.b,136);
  merge_person(keep,&source);
  memcpy(keep->b,spelling.b,188);
  /* A tie between two previously valid club snapshots is normal for a
   * confirmed identity. merge_person already selected one deterministically. */
  put32(keep->b+444,u32(keep->b+444)&~CLUB_CONFLICT);
  memcpy(redirect[nr].key,other->b,32);redirect[nr++].index=a;
  memcpy(redirect[nr].key,keep->b,32);redirect[nr++].index=a;
  drop[b]=1;
 }
 qsort(redirect,nr,sizeof *redirect,person_cmp);
 for(uint32_t i=0;i<c->ni&&nr;i++){
  ImportIssue *v=c->issues+i;
  if(u32(v->state)&&!ae_club_correction(v))continue;
  VariantIndex *r=bsearch(v->corrected.b,redirect,nr,sizeof *redirect,person_cmp);
  if(!r)continue;
  Person *keep=c->p+r->index;uint8_t a[32],b[32];
  if(!ae_signature(&v->corrected,a)||!ae_signature(keep,b)||memcmp(a,b,32))continue;
  if(ae_club_correction(v))v->corrected=*keep;
  else memcpy(v->corrected.b,keep->b,136);
 }
 uint32_t out=0;
 for(uint32_t i=0;i<c->n;i++)if(!drop[i])c->p[out++]=c->p[i];
 c->n=out;*removed=nr/2;
 if(nr)fprintf(stderr,"recomp: Nordic ae/ligature aliases consolidated: %u\n",*removed);
 free(index);free(redirect);free(drop);return 1;
}
