/* Verified against Olympedia 25982 and RSSSF antoniolidata.html.
 * Exact name/nation/year and the three observed dates: no generic day drift
 * or fuzzy DOB merging. Raw source snapshots and saved careers are unchanged. */
static int verified_antonioli(const Person *p)
{
 unsigned day=u16(p->b+190);
 return u16(p->b+188)==1969&&day>=255&&day<=257&&!u32(p->b+192)&&
  gold_ascii_equal((char*)p->b+32,"Francesco")&&gold_ascii_equal((char*)p->b+84,"Antonioli")&&gold_ascii_equal((char*)p->b+300,"Italy");
}
static void verified_catalog_births(Catalog *c)
{
 int present=0;for(uint32_t i=0;i<c->n&&!present;i++)present=verified_antonioli(c->p+i);
 if(!present)return;
 int edited=0,deleted=0;
 for(uint32_t i=0;i<c->ni;i++){
  ImportIssue *v=c->issues+i;unsigned state=u32(v->state);
  if((state==1||state==4)&&(verified_antonioli(&v->original)||verified_antonioli(&v->corrected))){edited|=state==1;deleted|=state==4;}
 }
 if(deleted){
  uint32_t out=0;for(uint32_t i=0;i<c->n;i++)if(!verified_antonioli(c->p+i))c->p[out++]=c->p[i];
  c->n=out;fprintf(stderr,"recomp: verified Antonioli variants excluded by local deletion; raw decisions retained\n");return;
 }
 if(edited){fprintf(stderr,"recomp: verified Antonioli birth consolidation deferred to explicit local edits\n");return;}
 unsigned changed=0;
 for(uint32_t i=0;i<c->n;i++)if(verified_antonioli(c->p+i)){
  Person *p=c->p+i,before=*p;put16(p->b+190,256);qualified_identity(p,p->b);
  changed+=memcmp(&before,p,sizeof before)!=0;
 }
 for(uint32_t i=0;i<c->ni;i++){
  ImportIssue *v=c->issues+i;
  if(!u32(v->state)&&verified_antonioli(&v->corrected)){put16(v->corrected.b+190,256);qualified_identity(&v->corrected,v->corrected.b);}
 }
 if(changed)fprintf(stderr,"recomp: verified Francesco Antonioli DOB 1969-09-14: %u source variants normalized before quality merge\n",changed);
}
