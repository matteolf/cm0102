/* User policy: no incomplete birth dates, surname-only identities are valid,
 * explicit no-club records remain unemployed, compatible duplicate sources
 * collapse to one logical person. Raw source rows remain in the audit. */
typedef struct {uint8_t key[32];uint32_t issue;} PolicySource;
typedef struct {unsigned added,removed,duplicates;int changed;} PolicyResult;
static int usable_birth(const Person *p)
{unsigned y=u16(p->b+188),d=u16(p->b+190);return y>=1800&&y<=9987&&d<365u+(unsigned)leap((int)y)&&!u32(p->b+192);}
static int player_quality(const Person *a,const Person *b)
{
 int ac=(int16_t)u16(a->b+357),bc=(int16_t)u16(b->b+357);if(ac!=bc)return ac>bc?1:-1;
 int ap=historical_potential_rank((int16_t)u16(a->b+359)),bp=historical_potential_rank((int16_t)u16(b->b+359));if(ap!=bp)return ap>bp?1:-1;
 int as=0,bs=0;for(unsigned i=27;i<=68;i++){as+=i==0x25||i==0x2d?20-a->b[352+i]:a->b[352+i];bs+=i==0x25||i==0x2d?20-b->b[352+i]:b->b[352+i];}
 if(as!=bs)return as>bs?1:-1;
 int cmp=memcmp(a,b,sizeof *a);return cmp<0?1:cmp>0?-1:0;
}
static int automatic_catalog(Catalog *c,PolicyResult *result)
{
 memset(result,0,sizeof *result);fprintf(stderr,"recomp: fase 1/5 filtro date: %u persone, %u errori\n",c->n,c->ni);
 /* Apply to corrected real dates, never raw unrecognized season dates. Keep
  * deletion markers so a modern homonym cannot undo an explicit deletion. */
 uint32_t kept=0;
 uint64_t progress_tick=host_unix_time_us();
 for(uint32_t i=0;i<c->ni;i++){
  if(!(i%32768u)){uint64_t now=host_unix_time_us();if(now-progress_tick>=2000000u){fprintf(stderr,"recomp: filtro date: %u/%u\n",i,c->ni);progress_tick=now;}}
  ImportIssue *v=c->issues+i;unsigned state=u32(v->state);const Person *p=state==1?&v->corrected:&v->original;
  unsigned year=u16(p->b+188);
  if(state!=4&&(u32(v->id)!=UINT32_MAX||state==1)&&(state==1||u32(p->b+432))&&year&&!gold_intake_birth_allowed(p->b)){result->changed=1;continue;}
  if(kept!=i)c->issues[kept]=*v;kept++;
 }c->ni=kept;
 kept=0;for(uint32_t i=0;i<c->n;i++){
  unsigned year=u16(c->p[i].b+188);
  if(year&&!gold_intake_birth_allowed(c->p[i].b)){result->removed++;result->changed=1;continue;}
  if(kept!=i)c->p[kept]=c->p[i];kept++;
 }c->n=kept;
 fprintf(stderr,"recomp: fase 2/5 esclusioni manuali\n");
 uint32_t nd=0;
 for(uint32_t i=0;i<c->ni;i++)if(u32(c->issues[i].state)==4)nd++;
 uint8_t *removed=nd?malloc((size_t)nd*32):NULL;if(nd&&!removed)return 0;uint32_t di=0;
 for(uint32_t i=0;i<c->ni;i++)if(u32(c->issues[i].state)==4)memcpy(removed+32*di++,c->issues[i].corrected.b,32);
 if(nd)qsort(removed,nd,32,person_cmp);
 fprintf(stderr,"recomp: fase 3/5 indicizzazione errori\n");
 PolicySource *sources=malloc((size_t)(c->ni?c->ni:1)*sizeof *sources);if(!sources){free(removed);return 0;}uint32_t n=0;
 for(uint32_t i=0;i<c->ni;i++){
  ImportIssue *v=c->issues+i;unsigned state=u32(v->state);if(state==2||state==4||u32(v->id)==UINT32_MAX)continue;
  Person p=state==1?v->corrected:v->original;
  if(!usable_birth(&p)){
   /* Unknown metadata is not a recoverable player snapshot, but a genuinely
    * absent birth year can still be excluded instead of flooding the CSV. */
   if(!u16(p.b+188)||u16(p.b+188)<1800||u32(p.b+192)||u32(v->recoverable)){
    put32(v->state,2);result->changed=1;
   }continue;
  }
  if(!u32(v->recoverable)||!p.b[84]||!p.b[300]||!identity(&p))continue;
  if(nd&&bsearch(p.b,removed,nd,32,person_cmp))continue;
  int free=(u32(p.b+444)&FREE_AGENT)||(p.b[430]=='F'&&p.b[431]=='A')||strstr((char *)v->source_values,"club_id=-1;")!=NULL;
  if(!p.b[196]&&!p.b[248]&&free){put32(p.b+444,(u32(p.b+444)&~(CAREER|CLUB_CONFLICT))|FREE_AGENT);gold_historical_free_marker(p.b,1);}
  else if(!p.b[196]||!p.b[248])continue;
  if(memcmp(&v->corrected,&p,sizeof p)){v->corrected=p;result->changed=1;}
  memcpy(sources[n].key,p.b,32);sources[n++].issue=i;
 }
 fprintf(stderr,"recomp: fase 4/5 ordinamento di %u indici\n",n);
 qsort(sources,n,sizeof *sources,person_cmp);Catalog added={0};
 fprintf(stderr,"recomp: fase 5/5 unione duplicati\n");
 for(uint32_t start=0;start<n;){
  uint32_t end=start+1;while(end<n&&!memcmp(sources[start].key,sources[end].key,32))end++;
  Person merged=c->issues[sources[start].issue].corrected,best=merged;int compatible=1;
  put32(merged.b+444,u32(merged.b+444)&~HOMONYM);
  for(uint32_t j=start+1;j<end;j++){
   Person p=c->issues[sources[j].issue].corrected;
   if(memcmp(best.b+188,p.b+188,4)||!same_text(best.b+300,p.b+300))compatible=0;
   if(player_quality(&p,&best)>0)best=p;
   put32(p.b+444,u32(p.b+444)&~HOMONYM);merge_person(&merged,&p);
  }
  if(!compatible){unsigned flags=u32(merged.b+444)|HOMONYM;merged=best;put32(merged.b+444,flags);}
  else {put32(merged.b+444,u32(merged.b+444)&~HOMONYM);if(end-start>1)result->duplicates+=end-start-1;}
  Person *target=c->n?bsearch(&merged,c->p,c->n,sizeof *c->p,person_cmp):NULL;
  int corrected=0;for(uint32_t j=start;j<end;j++)if(u32(c->issues[sources[j].issue].state)==1)corrected=1;
  if(target&&corrected)merged=*target;
  if(target){
   if(!corrected){Person prior=*target;merge_person(&prior,&merged);if(compatible&&!memcmp(target->b+188,merged.b+188,4)&&same_text(target->b+300,merged.b+300))put32(prior.b+444,u32(prior.b+444)&~HOMONYM);merged=prior;}
   if(memcmp(target,&merged,sizeof merged)){*target=merged;result->changed=1;}}
  else {if(!grow(&added,added.n+1)){free(sources);free(removed);catalog_free(&added);return 0;}added.p[added.n++]=merged;result->added++;result->changed=1;}
  for(uint32_t j=start;j<end;j++){
   ImportIssue *v=c->issues+sources[j].issue;if(u32(v->state)==1)continue;
   unsigned state=(u32(merged.b+444)&REVIEW)?0:3;
   if(u32(v->state)!=state){put32(v->state,state);result->changed=1;}
   if(!state&&strcmp((char *)v->reason,review_reason(u32(merged.b+444)))){snprintf((char *)v->reason,48,"%s",review_reason(u32(merged.b+444)));result->changed=1;}
  }
  start=end;
  if(!(start%4096u)||start==n){uint64_t now=host_unix_time_us();if(start==n||now-progress_tick>=2000000u){fprintf(stderr,"recomp: unione duplicati: %u/%u\n",start,n);progress_tick=now;}}
 }
 free(sources);free(removed);
 if(added.n){if(!grow(c,c->n+added.n)){catalog_free(&added);return 0;}memcpy(c->p+c->n,added.p,(size_t)added.n*sizeof *c->p);c->n+=added.n;qsort(c->p,c->n,sizeof *c->p,person_cmp);}catalog_free(&added);
 uint32_t out=0;for(uint32_t i=0;i<c->n;i++){
  if(!usable_birth(c->p+i)){result->removed++;result->changed=1;continue;}
  c->p[out++]=c->p[i];
 }c->n=out;return 1;
}
/* One pending CSV line per derived identity; nameless/invalid identities retain
 * their separate source rows. Choose the best intact source as representative. */
static int compact_issues(const Catalog *c,uint8_t **show,uint32_t **counts)
{
 *show=calloc(c->ni?c->ni:1,1);*counts=calloc(c->ni?c->ni:1,sizeof **counts);PolicySource *sources=malloc((size_t)(c->ni?c->ni:1)*sizeof *sources);
 if(!*show||!*counts||!sources){free(*show);free(*counts);free(sources);*show=NULL;*counts=NULL;return 0;}uint32_t n=0;
 for(uint32_t i=0;i<c->ni;i++)if(!u32(c->issues[i].state)){
  Person p=c->issues[i].corrected;(*show)[i]=1;(*counts)[i]=1;
  if(identity(&p)){memcpy(sources[n].key,p.b,32);sources[n++].issue=i;}
 }
 qsort(sources,n,sizeof *sources,person_cmp);
 for(uint32_t start=0;start<n;){uint32_t end=start+1,best=sources[start].issue;
  while(end<n&&!memcmp(sources[start].key,sources[end].key,32))end++;
  for(uint32_t i=start;i<end;i++){uint32_t k=sources[i].issue;(*show)[k]=0;if(player_quality(&c->issues[k].corrected,&c->issues[best].corrected)>0)best=k;}
  (*show)[best]=1;(*counts)[best]=end-start;start=end;
 }free(sources);return 1;
}
