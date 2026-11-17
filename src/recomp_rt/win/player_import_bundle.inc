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
int player_import_bundle_pending(void)
{
 char bundle[1600],dir[1600],token[17],path[1800],done[17];
 if(!bundled_folder(bundle,sizeof bundle)||current(bundle,token)!=1||!folder(dir,sizeof dir))return 0;
 snprintf(path,sizeof path,"%s/installed-bundle",dir);FILE *f=host_fopen(path,"rb");if(!f)return 1;
 int same=fread(done,1,17,f)==17&&!memcmp(done,token,16)&&done[16]=='\n';fclose(f);return !same;
}
int player_import_install_bundle(const char *bundle,char *report,size_t room)
{
 Catalog local={0},incoming={0};char dir[1600],token[17],old[17],path[1800],temp[1800],target[1800];
 uint8_t *protected=NULL,*corrected=NULL;uint32_t np=0,nc=0,ready=0,added=0;int ok=0;intptr_t held=-1;
 if(!bundle||current(bundle,token)!=1||!folder(dir,sizeof dir)||!mkdirs(dir)){message(report,room,"Pacchetto installer non disponibile.");return 0;}
 snprintf(path,sizeof path,"%s/import.lock",dir);held=import_lock(path);if(held==-1){message(report,room,"Importazione gia in corso. Aggiornamento rinviato.");return 0;}
 snprintf(path,sizeof path,"%s/installed-bundle",dir);FILE *mark=host_fopen(path,"rb");
 if(mark){char done[17];int same=fread(done,1,17,mark)==17&&!memcmp(done,token,16)&&done[16]=='\n';fclose(mark);if(same&&current(dir,old)==1){message(report,room,"Catalogo installer gia aggiornato; correzioni locali conservate.");ok=1;goto done;}}
 if(!load_catalog(bundle,&incoming)){message(report,room,"Catalogo installer danneggiato. Dati locali conservati.");goto done;}
 snprintf(path,sizeof path,"%s/players-%s.bin",bundle,token);if(!generation_crc(path,0)){message(report,room,"Pacchetto giocatori installer non valido. Dati locali conservati.");goto done;}
 int exists=current(dir,old);if(exists<0||(exists==1&&!load_catalog(dir,&local))){message(report,room,"Catalogo locale non valido: nessuna sostituzione automatica.");goto done;}
 protected=bundle_manual_keys(&local,&np);corrected=bundle_manual_keys(&incoming,&nc);if(!protected||!corrected)goto memory;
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
  else {issues[n++]=bundle_manual(l)||bundle_has(protected,np,&r->corrected)?*l:*r;a++;b++;}
 }
 free(local.issues);local.issues=issues;local.ni=n;local.issue_cap=n;
 /* Profiles are already consolidated on both sides. Replaying historical
  * accepted snapshots here would overwrite later, better attributes. The
  * saver still enforces local deletion overlays and canonical identities. */
 if(!save_catalog(dir,&local,&ready)){message(report,room,"Aggiornamento non salvato: %s. Generazione precedente conservata.",save_error);goto done;}
 snprintf(temp,sizeof temp,"%s/installed-bundle.tmp",dir);snprintf(target,sizeof target,"%s/installed-bundle",dir);
 mark=host_fopen(temp,"wb");if(!mark){message(report,room,"Catalogo aggiornato; indicatore non salvato. Riprovare.");goto done;}
 int written=fwrite(token,1,16,mark)==16&&fputc('\n',mark)!=EOF;if(!flush_close(mark)||!written||replace_manifest(temp,target)){message(report,room,"Catalogo aggiornato; indicatore non salvato. Riprovare.");goto done;}
 message(report,room,"Database aggiornato: %u giocatori disponibili, %u identita aggiunte. Correzioni ed eliminazioni locali conservate. Salvataggi invariati.",ready,added);ok=1;goto done;
 memory:message(report,room,"Memoria/limiti insufficienti. Database locale precedente conservato.");
 done:free(protected);free(corrected);catalog_free(&incoming);catalog_free(&local);if(held!=-1)import_unlock(held);return ok;
}
