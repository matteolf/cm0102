/* Installer catalogue update: immutable generations and local manual decisions
 * take precedence. Runs in the external preparer, never on the UI thread. */
static int bundle_key_cmp(const void *a,const void *b){return memcmp(a,b,32);}
static int bundle_manual(const ImportIssue *v){unsigned s=u32(v->state);return s==1||s==4;}
static uint8_t *bundle_manual_keys(const Catalog *c,uint32_t *n)
{
 uint8_t *keys=malloc((size_t)(c->ni?c->ni:1)*64);if(!keys)return NULL;*n=0;
 for(uint32_t i=0;i<c->ni;i++)if(bundle_manual(c->issues+i)){memcpy(keys+32u*(*n)++,c->issues[i].corrected.b,32);memcpy(keys+32u*(*n)++,c->issues[i].original.b,32);}
 qsort(keys,*n,32,bundle_key_cmp);return keys;
}
static int bundle_has(const uint8_t *keys,uint32_t n,const Person *p){static const uint8_t zero[32];return n&&memcmp(p->b,zero,32)&&bsearch(p->b,keys,n,32,bundle_key_cmp)!=NULL;}
static int bundle_user_decision(const Catalog *local,const Catalog *baseline,const ImportIssue *v)
{
 unsigned state=u32(v->state);if(state!=1&&state!=2&&state!=4)return 0;
 if(state==4||!baseline->ns)return 1;
 const ImportIssue *prior=baseline->ni?bsearch(v,baseline->issues,baseline->ni,sizeof *v,bundle_key_cmp):NULL;
 if(!prior||u32(prior->state)!=state||memcmp(&prior->original,&v->original,sizeof(Person))||memcmp(&prior->corrected,&v->corrected,sizeof(Person)))return 1;
 if(state==1){
  const Person *p=local->n?bsearch(&v->corrected,local->p,local->n,sizeof(Person),person_cmp):NULL;
  const Person *old=baseline->n?bsearch(&v->corrected,baseline->p,baseline->n,sizeof(Person),person_cmp):NULL;
  if((p!=NULL)!=(old!=NULL)||(p&&memcmp(p,old,sizeof *p)))return 1;
 }
 return 0;
}
static uint8_t *bundle_local_keys(const Catalog *local,const Catalog *baseline,uint32_t *n,uint8_t **decisions,uint32_t *nd)
{
 uint8_t *keys=malloc((size_t)(local->ni?local->ni:1)*64);*decisions=malloc((size_t)(local->ni?local->ni:1)*32);*n=*nd=0;
 if(!keys||!*decisions){free(keys);free(*decisions);*decisions=NULL;return NULL;}
 for(uint32_t i=0;i<local->ni;i++){
  const ImportIssue *v=local->issues+i;if(!bundle_user_decision(local,baseline,v))continue;
  memcpy(*decisions+32u*(*nd)++,v->key,32);
  if(bundle_manual(v)){memcpy(keys+32u*(*n)++,v->corrected.b,32);memcpy(keys+32u*(*n)++,v->original.b,32);}
 }
 qsort(keys,*n,32,bundle_key_cmp);qsort(*decisions,*nd,32,bundle_key_cmp);return keys;
}
static const char *bundle_marker_name(const char *bundle)
{
 const char *leaf=strrchr(bundle,'/');if(!leaf)leaf=strrchr(bundle,'\\');leaf=leaf?leaf+1:bundle;
 if(!strcasecmp(leaf,"ScoutingImports"))return "installed-scouting-bundle";
 if(!strcasecmp(leaf,"EarlyFootballImports"))return "installed-early-football-bundle";
 if(!strcasecmp(leaf,"IndependentHistoricalImports"))return "installed-independent-historical-bundle";
 return !strcasecmp(leaf,"HistoricalImports")?"installed-historical-bundle":"installed-bundle";
}
static int bundle_pending_at(const char *bundle,const char *marker)
{
 char dir[1600],token[17],path[1800],done[17];
 if(current(bundle,token)!=1||!folder(dir,sizeof dir))return 0;
 snprintf(path,sizeof path,"%s/%s",dir,marker);FILE *f=host_fopen(path,"rb");if(!f)return 1;
 int same=fread(done,1,17,f)==17&&!memcmp(done,token,16)&&done[16]=='\n';fclose(f);return !same;
}
int player_import_historical_installed(void)
{
 char dir[1600],path[1800],done[17];if(!folder(dir,sizeof dir))return 0;
 snprintf(path,sizeof path,"%s/installed-historical-bundle",dir);FILE *f=host_fopen(path,"rb");if(!f)return 0;
 int ok=fread(done,1,17,f)==17&&done[16]=='\n';fclose(f);return ok;
}
int player_import_bundle_pending(void)
{
 char bundle[1600];
 if(bundled_folder(bundle,sizeof bundle)&&bundle_pending_at(bundle,"installed-bundle"))return 1;
 if(historical_bundled_folder(bundle,sizeof bundle)&&bundle_pending_at(bundle,"installed-historical-bundle"))return 1;
 if(scouting_bundled_folder(bundle,sizeof bundle)&&bundle_pending_at(bundle,"installed-scouting-bundle"))return 1;
 return early_bundled_folder(bundle,sizeof bundle)&&bundle_pending_at(bundle,"installed-early-football-bundle");
}

/* Add-only packages also recognize locally added legal/common-name variants.
 * Index once: never scan the full catalogue for every incoming player. */
static int bundle_existing_signature(const Person *p,int which,uint8_t out[32])
{
 char first[208],last[208],name[416],nation[208];
 if(which==1){normalized(name,p->b+136);if(!*name)return 0;}
 else{normalized(first,p->b+32);normalized(last,p->b+84);snprintf(name,sizeof name,"%s%s",first,last);}
 normalized(nation,p->b+300);if(!*name||!*nation||!usable_birth(p))return 0;
 SeasonsSha sha;seasons_sha_init(&sha);seasons_sha_update(&sha,p->b+188,4);
 seasons_sha_update(&sha,name,strlen(name)+1);seasons_sha_update(&sha,nation,strlen(nation)+1);hex_digest(&sha,out);return 1;
}
int player_import_install_bundle(const char *bundle,char *report,size_t room)
{
 Catalog local={0},incoming={0},baseline={0};char dir[1600],token[17],old[17],previous[17]={0},path[1800],temp[1800],target[1800];
 uint8_t *protected=NULL,*corrected=NULL,*decisions=NULL,*existing=NULL;uint32_t np=0,nc=0,nd=0,ne=0,ready=0,added=0,reassigned=0,rerated=0,consolidated=0;int ok=0;intptr_t held=-1;
 if(!bundle||current(bundle,token)!=1||!folder(dir,sizeof dir)||!mkdirs(dir)){message(report,room,"Pacchetto installer non disponibile.");return 0;}
 snprintf(path,sizeof path,"%s/import.lock",dir);held=import_lock(path);if(held==-1){message(report,room,"Importazione gia in corso. Aggiornamento rinviato.");return 0;}
 snprintf(path,sizeof path,"%s/%s",dir,bundle_marker_name(bundle));FILE *mark=host_fopen(path,"rb");
 if(mark){char done[17];int valid=fread(done,1,17,mark)==17&&done[16]=='\n';if(valid)for(unsigned i=0;i<16;i++)if(!((done[i]>='0'&&done[i]<='9')||(done[i]>='a'&&done[i]<='f')))valid=0;int same=valid&&!memcmp(done,token,16);if(valid)memcpy(previous,done,16);fclose(mark);if(same&&current(dir,old)==1){message(report,room,"Catalogo installer gia aggiornato; correzioni locali conservate.");ok=1;goto done;}}
 if(!load_catalog(bundle,&incoming)){message(report,room,"Catalogo installer danneggiato. Dati locali conservati.");goto done;}
 snprintf(path,sizeof path,"%s/players-%s.bin",bundle,token);if(!generation_crc(path,0)){message(report,room,"Pacchetto giocatori installer non valido. Dati locali conservati.");goto done;}
 int exists=current(dir,old);if(exists<0||(exists==1&&!load_catalog(dir,&local))){message(report,room,"Catalogo locale non valido: nessuna sostituzione automatica.");goto done;}
 const char *marker=bundle_marker_name(bundle);
 int add_only=!strcmp(marker,"installed-scouting-bundle")||!strcmp(marker,"installed-early-football-bundle")||!strcmp(marker,"installed-independent-historical-bundle");
 if(add_only&&local.n){
  existing=malloc((size_t)local.n*2*32);if(!existing)goto memory;
  for(uint32_t i=0;i<local.n;i++)for(int j=0;j<2;j++)if(bundle_existing_signature(local.p+i,j,existing+32u*ne))ne++;
  qsort(existing,ne,32,bundle_key_cmp);
 }
 /* This installer names the exact immutable generation its corrections
  * were based on. Another independent lot may have moved the marker. */
 snprintf(path,sizeof path,"%s/factory-previous",bundle);
 FILE *reference=host_fopen(path,"rb");
 if(reference){
  char pinned[17];int valid=fread(pinned,1,17,reference)==17&&pinned[16]=='\n'&&fgetc(reference)==EOF;
  fclose(reference);
  for(unsigned i=0;valid&&i<16;i++)if(!((pinned[i]>='0'&&pinned[i]<='9')||(pinned[i]>='a'&&pinned[i]<='f')))valid=0;
  if(!valid){message(report,room,"Riferimento storico non valido. Dati locali conservati.");goto done;}
  memcpy(previous,pinned,16);previous[16]=0;
 }
 /* The previous immutable bundled generation remains in the installer cache
  * until synchronization succeeds. Compare against it to separate shipped
  * corrections from real local edits. Missing reference -> conservative keep. */
 if(*previous&&strcmp(previous,token)){
  if(!load_catalog_token(bundle,previous,&baseline))catalog_free(&baseline);
  else if(baseline.ni)qsort(baseline.issues,baseline.ni,sizeof *baseline.issues,bundle_key_cmp);
 }
 protected=bundle_local_keys(&local,&baseline,&np,&decisions,&nd);corrected=bundle_manual_keys(&incoming,&nc);if(!protected||!corrected)goto memory;
 /* Renames in the distributed catalogue must not resurrect a locally
  * deleted/renamed original under its new spelling. Follow original IDs. */
 uint8_t *expanded=realloc(protected,(size_t)(np+incoming.ni+1)*32);if(!expanded)goto memory;protected=expanded;
 uint32_t initial=np;
 for(uint32_t i=0;i<incoming.ni;i++)if(bundle_has(protected,initial,&incoming.issues[i].original)&&!bundle_has(protected,initial,&incoming.issues[i].corrected))memcpy(protected+32u*np++,incoming.issues[i].corrected.b,32);
 qsort(protected,np,32,bundle_key_cmp);
 if(!grow(&local,local.n+incoming.n))goto memory;
 /* Append and sort only after selecting each common identity. Existing local
  * edits win even if the bundled issue has a different source/key. */
 uint32_t original=local.n;
 for(uint32_t i=0;i<incoming.n;i++){
  Person *p=incoming.p+i,*prior=original?bsearch(p,local.p,original,sizeof *p,person_cmp):NULL;
  if(bundle_has(protected,np,p))continue;
  if(add_only){
   /* A later factory bundle may attach its formerly clubless profiles to the
    * newly created clubs. Only an exact unchanged factory row qualifies;
    * local edits, exclusions, attributes and live careers remain authoritative. */
   if(prior&&baseline.n&&!prior->b[196]&&p->b[196]){
    Person *base=bsearch(prior,baseline.p,baseline.n,sizeof *prior,person_cmp);
    if(base&&!memcmp(prior,base,sizeof *prior)){
     Person next=*base;memcpy(next.b+196,p->b+196,104);put32(next.b+444,u32(next.b+444)&~FREE_AGENT);
     if(!memcmp(&next,p,sizeof next)){*prior=next;reassigned++;}
    }
   }
   /* Replace a shipped ability estimate only when the whole local row is
    * still byte-identical to the previous immutable factory generation.
    * Names, dates, club, personality and provenance must also stay unchanged. */
   if(prior&&baseline.n){
    Person *base=bsearch(prior,baseline.p,baseline.n,sizeof *prior,person_cmp);
    if(base&&!memcmp(prior,base,sizeof *prior)){
     Person next=*base;memcpy(next.b+352,p->b+352,70);
     if(memcmp(prior,p,sizeof *prior)&&!memcmp(&next,p,sizeof next)){*prior=next;rerated++;}
    }
   }
   uint8_t key[32];int known=prior!=NULL;
   for(int j=0;j<2&&!known;j++)if(bundle_existing_signature(p,j,key)&&ne&&bsearch(key,existing,ne,32,bundle_key_cmp))known=1;
   if(known)continue;
  }
  if(prior){if(bundle_has(corrected,nc,p))*prior=*p;else merge_person(prior,p);}
  else {local.p[local.n++]=*p;added++;}
 }
 free(incoming.p);incoming.p=NULL;incoming.n=0;
 if(local.n)qsort(local.p,local.n,sizeof *local.p,person_cmp);
 /* Sources retain the original ZIP IDs and provenance. */
 for(uint32_t i=0;i<incoming.ns;i++){
  int found=0;for(uint32_t j=0;j<local.ns;j++)if(!memcmp(local.sources+j*32,incoming.sources+i*32,32)){found=1;break;}
  if(found)continue;if(local.ns>=10000)goto memory;
  uint8_t *sources=realloc(local.sources,(size_t)(local.ns+1)*32);if(!sources)goto memory;local.sources=sources;
  ImportSource *meta=realloc(local.meta,(size_t)(local.ns+1)*sizeof *meta);if(!meta)goto memory;local.meta=meta;
  memcpy(local.sources+local.ns*32,incoming.sources+i*32,32);local.meta[local.ns++]=incoming.meta[i];
 }
 if(local.ni)qsort(local.issues,local.ni,sizeof *local.issues,bundle_key_cmp);if(incoming.ni)qsort(incoming.issues,incoming.ni,sizeof *incoming.issues,bundle_key_cmp);
 if((uint64_t)local.ni+incoming.ni>MAX_IDENTITIES*4u)goto memory;
 ImportIssue *issues=malloc((size_t)(local.ni+incoming.ni+1)*sizeof *issues);if(!issues)goto memory;
 uint32_t a=0,b=0,n=0;
 while(a<local.ni||b<incoming.ni){
  ImportIssue *l=a<local.ni?local.issues+a:NULL,*r=b<incoming.ni?incoming.issues+b:NULL;
  int cmp=!l?1:!r?-1:memcmp(l->key,r->key,32);
  if(cmp<0){issues[n++]=*l;a++;}
  else if(cmp>0){if(!bundle_has(protected,np,&r->corrected))issues[n++]=*r;b++;}
  else {issues[n++]=(nd&&bsearch(l->key,decisions,nd,32,bundle_key_cmp))||bundle_has(protected,np,&r->corrected)?*l:*r;a++;b++;}
 }
 free(local.issues);local.issues=issues;local.ni=n;local.issue_cap=n;
 /* Profiles are already consolidated on both sides. Replaying historical
  * accepted snapshots here would overwrite later, better attributes. The
  * saver still enforces local deletion overlays and canonical identities. */
 uint32_t before_save=local.n;
 if(!save_catalog(dir,&local,&ready)){message(report,room,"Aggiornamento non salvato: %s. Generazione precedente conservata.",save_error);goto done;}
 consolidated=before_save-local.n;
 snprintf(temp,sizeof temp,"%s/%s.tmp",dir,bundle_marker_name(bundle));snprintf(target,sizeof target,"%s/%s",dir,bundle_marker_name(bundle));
 mark=host_fopen(temp,"wb");if(!mark){message(report,room,"Catalogo aggiornato; indicatore non salvato. Riprovare.");goto done;}
 int written=fwrite(token,1,16,mark)==16&&fputc('\n',mark)!=EOF;if(!flush_close(mark)||!written||replace_manifest(temp,target)){message(report,room,"Catalogo aggiornato; indicatore non salvato. Riprovare.");goto done;}
 message(report,room,"Database aggiornato: %u giocatori disponibili, %u identita aggiunte, %u club corretti, %u profili rivalutati, %u duplicati consolidati. Correzioni ed eliminazioni locali conservate. Salvataggi invariati.",ready,added,reassigned,rerated,consolidated);ok=1;goto done;
 memory:message(report,room,"Memoria/limiti insufficienti. Database locale precedente conservato.");
 done:free(protected);free(corrected);free(decisions);free(existing);catalog_free(&baseline);catalog_free(&incoming);catalog_free(&local);if(held!=-1)import_unlock(held);return ok;
}

int player_import_install_all_bundles(char *report,size_t room)
{
 char bundle[1600],token[17],cleanup[400];int found=0;
 if(bundled_folder(bundle,sizeof bundle)&&current(bundle,token)==1){
  found=1;if(!player_import_install_bundle(bundle,report,room))return 0;
  player_import_prune_bundle(bundle,cleanup,sizeof cleanup);
 }
 if(historical_bundled_folder(bundle,sizeof bundle)&&current(bundle,token)==1){
  found=1;if(!player_import_install_bundle(bundle,report,room))return 0;
  player_import_prune_bundle(bundle,cleanup,sizeof cleanup);
 }
 if(early_bundled_folder(bundle,sizeof bundle)&&current(bundle,token)==1){
  found=1;if(!player_import_install_bundle(bundle,report,room))return 0;
  player_import_prune_bundle(bundle,cleanup,sizeof cleanup);
 }
 if(scouting_bundled_folder(bundle,sizeof bundle)&&current(bundle,token)==1){
  found=1;if(!player_import_install_bundle(bundle,report,room))return 0;
  player_import_prune_bundle(bundle,cleanup,sizeof cleanup);
 }
 if(found){if(player_import_prune_obsolete(cleanup,sizeof cleanup))fprintf(stderr,"recomp: %s\n",cleanup);}
 else message(report,room,"Pacchetto installer non disponibile.");return found;
}
