/* Permanent catalogue repair, never part of save loading or daily intake.
 * Retain original source snapshots and player identities for audit/reimport. */
#include "club_aliases.h"
typedef struct {char name[52],nation[52],key[52];} CatalogClub;
static int catalog_club_cmp(const void *a,const void *b)
{
 const CatalogClub *x=a,*y=b;int n=strcasecmp(x->nation,y->nation);
 return n?n:strcasecmp(x->key,y->key);
}
static unsigned normalize_catalog_clubs(Catalog *c)
{
 CatalogClub *clubs=calloc(c->n?c->n:1,sizeof *clubs);if(!clubs)return UINT32_MAX;
 unsigned n=0,changed=0;
 /* Canonicalize senior translations in both accepted records and proposals.
  * The raw import snapshots are not modified; subsidiary labels remain
  * distinct until the normal parent-resolution pass below. */
 for(unsigned group=0;group<2;group++){
  uint32_t count=group?c->ni:c->n;
  for(uint32_t i=0;i<count;i++){
   Person *p=group?&c->issues[i].corrected:c->p+i;
   const char *name=gold_club_translation((const char*)p->b+196,(const char*)p->b+248);
   if(name){
    const char *federation=gold_club_federation((const char*)p->b+248);
    if(strcmp(name,(const char*)p->b+196)||federation!=(const char*)p->b+248){
     memset(p->b+196,0,52);memcpy(p->b+196,name,strlen(name));
     if(federation!=(const char*)p->b+248){memset(p->b+248,0,52);memcpy(p->b+248,federation,strlen(federation));}
     changed++;
    }
   }
  }
 }
 for(uint32_t i=0;i<c->n;i++){
  const uint8_t *p=c->p[i].b;char parent[52];
  if(!p[196]||!p[248]||gold_club_subsidiary_parent((const char*)p+196,(const char*)p+248,parent))continue;
  memcpy(clubs[n].name,p+196,52);memcpy(clubs[n].nation,p+248,52);gold_club_parent_key(clubs[n].name,clubs[n].key);n++;
 }
 qsort(clubs,n,sizeof *clubs,catalog_club_cmp);
 for(unsigned group=0;group<2;group++){
  uint32_t count=group?c->ni:c->n;
  for(uint32_t i=0;i<count;i++){
   Person *p=group?&c->issues[i].corrected:c->p+i;CatalogClub key;char parent[52];
   if(!gold_club_subsidiary_parent((const char*)p->b+196,(const char*)p->b+248,parent))continue;
   memset(&key,0,sizeof key);strcpy(key.name,parent);memcpy(key.nation,p->b+248,52);gold_club_parent_key(parent,key.key);
   char national[52];gold_club_parent_key(key.nation,national);if(!strcmp(key.key,national))continue;
   CatalogClub *found=bsearch(&key,clubs,n,sizeof *clubs,catalog_club_cmp);
   if(found){
    size_t at=(size_t)(found-clubs),first=at,last=at+1;
    while(first&&!catalog_club_cmp(&key,clubs+first-1))first--;
    while(last<n&&!catalog_club_cmp(&key,clubs+last))last++;
    /* Keys only discard legal club words or use the explicit language alias
     * table. Prefer an exact name, then the most represented senior spelling. */
    CatalogClub *choice=NULL;unsigned best=0;
    for(size_t j=first;j<last;j++){
     if(!strcasecmp(clubs[j].name,parent)){choice=clubs+j;break;}
     unsigned frequency=0;for(size_t k=first;k<last;k++)frequency+=!strcasecmp(clubs[j].name,clubs[k].name);
     if(frequency>best){best=frequency;choice=clubs+j;}
    }
    found=choice;
   }
   if(!found)continue; /* National sides/orphans are not invented clubs. */
   memset(p->b+196,0,52);memcpy(p->b+196,found->name,strlen(found->name));changed++;
  }
 }
 free(clubs);if(changed)fprintf(stderr,"recomp: catalog: %u translated or subsidiary club references normalized\n",changed);
 return changed;
}
