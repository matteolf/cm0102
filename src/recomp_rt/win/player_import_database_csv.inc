/* An explicitly identified COMPLETE catalogue snapshot. Missing rows mean
 * deletion only in this format; legacy error reports remain selective. */
#define DB_COLS 18
static const char db_marker[]="#CM0102_DATABASE_CSV_V1;";
static const char db_header[]="tipo;chiave;nome;cognome;data_nascita;nazione;club;nazione_club;abilita_attuale;abilita_potenziale;ruolo;errore;cosa_correggere;zip_origine;id_sorgente;attributi;personalita;azione";
static void byte_hex(const uint8_t *p,size_t n,char *out)
{static const char h[]="0123456789abcdef";for(size_t i=0;i<n;i++){out[i*2]=h[p[i]>>4];out[i*2+1]=h[p[i]&15];}out[2*n]=0;}
static int hex_bytes(const char *s,uint8_t *out,size_t n)
{
 if(strlen(s)!=n*2)return 0;
 for(size_t i=0;i<n;i++){unsigned v=0;for(int j=0;j<2;j++){unsigned b=(unsigned char)s[2*i+j];if(b>='0'&&b<='9')b-='0';else if(b>='a'&&b<='f')b=b-'a'+10;else if(b>='A'&&b<='F')b=b-'A'+10;else return 0;v=v*16+b;}out[i]=(uint8_t)v;}return 1;
}
static void db_person_fields(const Person *p,char values[DB_COLS][192])
{
 memset(values,0,DB_COLS*192);utf8_text(p->b+32,values[2]);utf8_text(p->b+84,values[3]);birth_text(p,values[4]);
 utf8_text(p->b+300,values[5]);utf8_text(p->b+196,values[6]);utf8_text(p->b+248,values[7]);
 snprintf(values[8],192,"%d",(int16_t)u16(p->b+357));snprintf(values[9],192,"%d",(int16_t)u16(p->b+359));
 strcpy(values[10],"DA_DATI");byte_hex(p->b+352,70,values[15]);byte_hex(p->b+422,8,values[16]);
}
static int db_fields_changed(const Person *p,char fields[DB_COLS][2048])
{
 char old[DB_COLS][192];db_person_fields(p,old);
 for(int i=2;i<=10;i++)if(strcmp(old[i],fields[i]))return 1;
 return strcmp(old[15],fields[15])||strcmp(old[16],fields[16]);
}
static int db_orphan(const Catalog *c,const DeletedIndex *deleted,const ImportIssue *v)
{
 if(u32(v->state)||deleted_person(deleted,&v->corrected))return 0;
 /* A rejected source may share a name key with a different valid player.
  * Keep that source independently removable: deleting the source row must
  * never mean deleting the valid homonym's player row. */
 if(!strcmp((char*)v->reason,"NAME_MISSING")||!strcmp((char*)v->reason,"NATIONALITY_MISSING"))return 1;
 return !c->n||!bsearch(&v->corrected,c->p,c->n,sizeof *c->p,person_cmp);
}
static int export_database_csv(const char *dir,const Catalog *c)
{
 char path[1800],temp[1800],token[17]="0000000000000000";int found=current(dir,token);if(found<0)return 0;
 snprintf(path,sizeof path,"%s/database.csv",dir);snprintf(temp,sizeof temp,"%s/database.csv.tmp",dir);
 DeletedIndex deleted;if(!deleted_index(c,&deleted))return 0;
 /* Sorted provenance lookups avoid scanning all source rows per player. */
 IssueKey *sources=malloc((size_t)(c->ni?c->ni:1)*sizeof *sources);if(!sources){free(deleted.keys);return 0;}uint32_t ns=0;
 for(uint32_t i=0;i<c->ni;i++)if(u32(c->issues[i].state)!=4){const Person *p=u32(c->issues[i].state)==1?&c->issues[i].corrected:&c->issues[i].original;memcpy(sources[ns].key,p->b,32);sources[ns++].index=i;}
 qsort(sources,ns,sizeof *sources,person_cmp);
 FILE *f=host_fopen(temp,"wb");if(!f){free(sources);free(deleted.keys);return 0;}
 fprintf(f,"\xef\xbb\xbf%sg:%s",db_marker,token);for(int i=2;i<DB_COLS;i++)fputc(';',f);fprintf(f,"\r\n%s\r\n",db_header);
 for(uint32_t i=0;i<c->n+c->ni;i++){
  const Person *p;const ImportIssue *v=NULL;const char *type,*code;char key[65],id[32]="",values[DB_COLS][192];
  if(i<c->n){p=c->p+i;type="giocatore";code=(u32(p->b+444)&REVIEW)?review_reason(u32(p->b+444)):"OK";
   IssueKey *source=ns?bsearch(p->b,sources,ns,sizeof *sources,person_cmp):NULL;if(source)v=c->issues+source->index;digest_text(p->b,key);
  }else{v=c->issues+i-c->n;if(!db_orphan(c,&deleted,v))continue;p=&v->corrected;type="escluso";code=(const char *)v->reason;digest_text(v->key,key);}
  db_person_fields(p,values);if(v)snprintf(id,sizeof id,"%u",u32(v->id));const CsvReason *r=csv_reason(code);
  const char *fields[]={type,key,values[2],values[3],values[4],values[5],values[6],values[7],values[8],values[9],values[10],code,r?r->fix:"Verifica i dati originali.",v?source_name(c,v->source):"Catalogo precedente",id,values[15],values[16],""};
  for(int j=0;j<DB_COLS;j++){if(j)fputc(';',f);csv_field(f,fields[j]);}fputs("\r\n",f);
 }
 free(sources);free(deleted.keys);int ok=!ferror(f);if(!flush_close(f)||!ok){host_unlink(temp);return 0;}if(host_replace(temp,path)){host_unlink(temp);return 0;}return 1;
}
static int db_integer(const char *s,int fallback,int min,int max,int *value)
{
 if(!*s){*value=fallback;return 1;}char *end;errno=0;long n=strtol(s,&end,10);if(errno||*end||n<min||n>max)return 0;*value=(int)n;return 1;
}
static int db_role(Person *p,const char *s)
{
 static const struct{const char *name;unsigned line,side;} roles[]={
  {"GK",15,25},{"SW",16,25},{"DC",17,25},{"DL",17,24},{"DR",17,23},
  {"DMC",18,25},{"MC",19,25},{"ML",19,24},{"MR",19,23},
  {"AMC",20,25},{"AML",20,24},{"AMR",20,23},{"SC",21,25}};
 char list[128];if(!*s||strlen(s)>=sizeof list)return 0;strcpy(list,s);memset(p->b+352+15,0,12);
 for(char *part=list;part;){char *next=strchr(part,'/');if(next)*next++=0;int found=0;
  for(unsigned i=0;i<sizeof roles/sizeof *roles;i++)if(!strcmp(part,roles[i].name)){p->b[352+roles[i].line]=20;p->b[352+roles[i].side]=20;found=1;break;}
  if(!found)return 0;
  part=next;
 }return 1;
}
static int db_birth(const char *s,Person *p)
{
 /* Excel may localize ISO dates on save. Slash dates are explicitly Italian
  * day/month/year; never infer US order or invent missing birth dates. */
 char text[64];size_t n=strlen(s);while(n&&(s[n-1]==' '||s[n-1]=='\t'))n--;
 while(n&&(*s==' '||*s=='\t')){s++;n--;}
 if(n>=sizeof text)return 0;memcpy(text,s,n);text[n]=0;s=text;
 if(parse_birth(s,p))return 1;
 int d,m,y;char extra;if(sscanf(s,"%d/%d/%d%c",&d,&m,&y,&extra)!=3||y<1800||y>9987||m<1||m>12||d<1||d>mdays(y,m))return 0;
 char iso[32];snprintf(iso,sizeof iso,"%04d-%02d-%02d",y,m,d);return parse_birth(iso,p);
}
static const char *db_make_person(const Catalog *c,const Person *old,char fields[DB_COLS][2048],Person *p)
{
 if(old)*p=*old;else{memset(p,0,sizeof *p);memset(p->b+352+27,10,42);memset(p->b+422,10,8);}
 if(fields[2][0]&&!from_utf8(fields[2],p->b+32))return "nome mancante o non valido: massimo 50 caratteri CP1252, senza formule";
 if(!fields[2][0])memset(p->b+32,0,52);
 if(!from_utf8(fields[3],p->b+84))return "cognome mancante o non valido: massimo 50 caratteri CP1252, senza formule";
 if(!db_birth(fields[4],p))return "data_nascita non valida: usa AAAA-MM-GG, per esempio 2005-03-21";
 if(!gold_intake_birth_allowed(p->b))return "Nati prima del 01-01-1980: occorre una identita storica verificata con fine carriera";
 if(!from_utf8(fields[5],p->b+300))return "nazione mancante: copia il nome esatto da una riga valida";
 int unemployed=!fields[6][0]&&!fields[7][0];
 if(unemployed){memset(p->b+196,0,104);p->b[430]='F';p->b[431]='A';}
 else if(!from_utf8(fields[6],p->b+196)||!from_utf8(fields[7],p->b+248))return "club e nazione_club sono obbligatori: copia la coppia esatta da una riga valida";
 if(!identity(p))return "nome e cognome non formano un'identita valida";
 if(!mapping_known(c,p))return "nazione o coppia club/nazione_club non presenti nel catalogo: non usare sigle o traduzioni diverse";
 if(fields[15][0]&&!hex_bytes(fields[15],p->b+352,70))return "attributi non validi: conserva i 140 caratteri esportati, oppure lascia vuoto per un nuovo giocatore";
 if(fields[16][0]&&!hex_bytes(fields[16],p->b+422,8))return "personalita non valida: conserva i 16 caratteri esportati, oppure lascia vuoto per un nuovo giocatore";
 for(int i=15;i<=68;i++)if(p->b[352+i]>20)return "attributi fuori scala: i valori del database devono essere tra 0 e 20";
 for(int i=0;i<8;i++)if(p->b[422+i]>20)return "personalita fuori scala: valori tra 0 e 20";
 int ca,pa;if(!db_integer(fields[8],old?(int16_t)u16(old->b+357):50,0,200,&ca)||(!old&&!ca))return "abilita_attuale deve essere un intero da 1 a 200 (vuota per un nuovo giocatore = 50)";
 if(!db_integer(fields[9],old?(int16_t)u16(old->b+359):100,-2,200,&pa)||(!old&&pa==0)||(pa>0&&pa<ca))return "abilita_potenziale deve essere almeno l'abilita attuale e non oltre 200 (vuota per nuovo = 100)";
 put16(p->b+357,(unsigned)ca);put16(p->b+359,(unsigned)pa);
 if(!old||strcmp(fields[10],"DA_DATI"))if(!db_role(p,fields[10]))return "ruolo obbligatorio o non riconosciuto: GK, SW, DC, DL, DR, DMC, MC, ML, MR, AMC, AML, AMR, SC; separa piu ruoli con /";
 unsigned year=u16(p->b+188),snap=u32(p->b+432)/10000;
 if(!old){put32(p->b+432,(year+12)*10000+701);put32(p->b+436,year+12);put32(p->b+440,u32(p->b+432));}
 else if(snap&&(year>snap||snap-year>100))return "data_nascita incompatibile con la data del database originale: controlla anno e versione della fonte";
 unsigned flags=(old&&!unemployed)?(u32(old->b+444)&CAREER):0;
 if(unemployed)flags|=FREE_AGENT;else p->b[430]=p->b[431]=0;
 if((flags&CAREER)&&u32(p->b+436)<year+5u)return "data_nascita incompatibile con l'anno del primo club: correggi la fonte senza inventare una data";
 put32(p->b+444,flags);return NULL;
}
static int db_add_source(Catalog *c,const uint8_t digest[32],const char *path)
{
 for(uint32_t i=0;i<c->ns;i++)if(!memcmp(c->sources+32*i,digest,32))return 1;
 if(c->ns>=10000)return 0;
 uint8_t *sources=realloc(c->sources,(size_t)(c->ns+1)*32);if(!sources)return 0;c->sources=sources;
 ImportSource *meta=realloc(c->meta,(size_t)(c->ns+1)*sizeof *meta);if(!meta)return 0;c->meta=meta;memset(meta+c->ns,0,sizeof *meta);
 memcpy(c->sources+32*c->ns,digest,32);memcpy(meta[c->ns].digest,digest,32);const char *base=path;for(const char *s=path;*s;s++)if(*s=='/'||*s=='\\')base=s+1;
 snprintf((char *)meta[c->ns].filename,sizeof meta[c->ns].filename,"%s",base);uint64_t time=host_unix_time_us();put32(meta[c->ns].time,(uint32_t)time);put32(meta[c->ns].time+4,(uint32_t)(time>>32));c->ns++;return 1;
}
static int db_overlay(Catalog *c,const uint8_t digest[32],const Person *old,const Person *p)
{
 if(!issue_add(c,digest,"CSV database",c->ni,"CSV_MANUAL",old?old:p))return 0;
 ImportIssue *v=c->issues+c->ni-1;v->corrected=*p;put32(v->state,1);return 1;
}
static int db_delete(Catalog *c,const uint8_t digest[32],const Person *p)
{
 if(!issue_add(c,digest,"CSV eliminazioni",c->ni,"DELETED_BY_CSV",p))return 0;
 put32(c->issues[c->ni-1].state,4);return 1;
}
static void db_restore(Catalog *c,const Person *p)
{for(uint32_t i=0;i<c->ni;i++)if(u32(c->issues[i].state)==4&&!person_cmp(&c->issues[i].corrected,p))put32(c->issues[i].state,2);}
static void csv_result_file(const char *dir,const char *report)
{
 if(!report)return;
 char path[1800],temp[1800];snprintf(path,sizeof path,"%s/risultato-CSV.txt",dir);snprintf(temp,sizeof temp,"%s/risultato-CSV.txt.tmp",dir);
 FILE *f=host_fopen(temp,"wb");if(!f)return;int ok=fprintf(f,"%s\r\n",report)>=0;if(!flush_close(f)||!ok){host_unlink(temp);return;}if(host_replace(temp,path))host_unlink(temp);
}
static int import_database_csv(const char *path,char *report,size_t room)
{
 char dir[1600],lock[1800],token[17]="0000000000000000",meta[128]={0},header[512]={0},sha[65];uint8_t source[32];uint64_t bytes;
 Catalog c={0},wanted={0};DeletedIndex deleted={0};FILE *f=NULL;uint8_t *seen=NULL,*issue_seen=NULL;IssueKey *issues=NULL;
 unsigned line=1,row_line=1,added=0,updated=0,removed=0,skipped=0,unchanged=0,rows=0;int ok=0,change=0;const char *why="CSV completo non valido";
 if(!folder(dir,sizeof dir)||!mkdirs(dir)){message(report,room,"Cartella importazioni non disponibile.");return 0;}
 snprintf(lock,sizeof lock,"%s/import.lock",dir);intptr_t held=import_lock(lock);if(held==-1){message(report,room,"Importazione gia in corso.");return 0;}
 if(!load_catalog(dir,&c)||current(dir,token)<0){why="Catalogo danneggiato";goto invalid;}
 uint32_t base_n=c.n,base_ni=c.ni;
 if(!deleted_index(&c,&deleted)||!seasons_sha_file(path,&bytes,sha)||!decode_key(sha,source)){why="Impossibile leggere il CSV";goto invalid;}
 f=host_fopen(path,"rb");if(!f)goto invalid;
 if(!fgets(meta,sizeof meta,f))goto invalid;
 char *start=meta;if(!memcmp(start,"\xef\xbb\xbf",3))start+=3;start[strcspn(start,"\r\n")]=0;size_t ml=strlen(start);while(ml&&start[ml-1]==';')start[--ml]=0;
 why="File di un'altra generazione: usa Esporta database CSV e applica le modifiche alla nuova copia";
 if(strncmp(start,db_marker,strlen(db_marker))||(strncmp(start+strlen(db_marker),"g:",2)||strcmp(start+strlen(db_marker)+2,token)))goto invalid;
 line=row_line=2;why="Intestazione modificata: conserva nomi e ordine delle colonne";
 if(!fgets(header,sizeof header,f))goto invalid;
 header[strcspn(header,"\r\n")]=0;if(strcmp(header,db_header))goto invalid;
 seen=calloc(base_n?base_n:1,1);issue_seen=calloc(base_ni?base_ni:1,1);issues=malloc((size_t)(base_ni?base_ni:1)*sizeof *issues);
 if(!seen||!issue_seen||!issues){why="Memoria insufficiente";goto invalid;}
 for(uint32_t i=0;i<base_ni;i++){memcpy(issues[i].key,c.issues[i].key,32);issues[i].index=i;}qsort(issues,base_ni,sizeof *issues,person_cmp);
 char fields[DB_COLS][2048];int result;line=3;
 while(row_line=line,(result=csv_row_columns(f,fields,DB_COLS,&line))>0){
  int empty=1;for(int i=0;i<DB_COLS;i++)if(fields[i][0])empty=0;if(empty)continue;
  rows++;why="azione non riconosciuta: lascia vuoto oppure usa conferma o elimina";
  int remove=!strcmp(fields[17],"elimina")||!fields[4][0],confirm=!strcmp(fields[17],"conferma");if(fields[17][0]&&strcmp(fields[17],"elimina")&&!confirm)goto invalid;
  Person p;const Person *old=NULL;uint32_t issue=UINT32_MAX;int manual=!strcmp(fields[0],"nuovo")||(!fields[0][0]&&!fields[1][0]);
  if(manual&&!fields[4][0]){skipped++;change=1;continue;}
  if(manual){why="Una riga nuovo deve avere chiave vuota";if(fields[1][0]||remove)goto invalid;}
  else{
   uint8_t key[32];why="Chiave sconosciuta o duplicata: non modificarla e non duplicare righe esistenti";if(!decode_key(fields[1],key))goto invalid;
   if(!strcmp(fields[0],"giocatore")){
    Person *v=base_n?bsearch(key,c.p,base_n,sizeof *c.p,person_cmp):NULL;if(!v)goto invalid;uint32_t index=(uint32_t)(v-c.p);if(seen[index]++)goto invalid;old=v;
    if(remove){if(!db_delete(&c,source,old)){why="Memoria insufficiente";goto invalid;}removed++;change=1;continue;}
   }else if(!strcmp(fields[0],"escluso")){
    IssueKey *entry=base_ni?bsearch(key,issues,base_ni,sizeof *issues,person_cmp):NULL;if(!entry)goto invalid;issue=entry->index;
    if(issue_seen[issue]++||!db_orphan(&c,&deleted,c.issues+issue))goto invalid;
    old=&c.issues[issue].corrected;
    if(remove){put32(c.issues[issue].state,2);skipped++;change=1;continue;}
    if(!confirm&&!db_fields_changed(old,fields)){unchanged++;continue;}
    why="Riferimenti o versione database non ricostruibili dal CSV: leggi cosa_correggere e GUIDA-CSV.txt";
    if(!u32(c.issues[issue].recoverable)||u32(c.issues[issue].id)==UINT32_MAX||!strcmp((char *)c.issues[issue].reason,"DATABASE_NOT_RECOGNIZED")||!strcmp((char *)c.issues[issue].reason,"IDENTITY_INCOMPLETE"))goto invalid;
   }else{why="tipo non riconosciuto: giocatore, escluso oppure nuovo";goto invalid;}
  }
  if(old&&!manual&&!confirm&&!db_fields_changed(old,fields)){
   p=*old;unchanged++;
  }else{
   why=db_make_person(&c,manual?NULL:old,fields,&p);if(why)goto invalid;
   Person *collision=base_n?bsearch(&p,c.p,base_n,sizeof *c.p,person_cmp):NULL;
   why="Nome e cognome gia presenti: modifica la riga esistente, non aggiungere un duplicato";if(collision&&collision!=old)goto invalid;
   if(issue!=UINT32_MAX){c.issues[issue].corrected=p;put32(c.issues[issue].state,1);added++;change=1;}
   else if(manual){if(deleted_person(&deleted,&p))db_restore(&c,&p);if(!db_overlay(&c,source,NULL,&p)){why="Memoria insufficiente";goto invalid;}added++;change=1;}
   else if(memcmp(old,&p,sizeof p)){
    if(person_cmp(old,&p)&&!db_delete(&c,source,old)){why="Memoria insufficiente";goto invalid;}
    if(!db_overlay(&c,source,old,&p)){why="Memoria insufficiente";goto invalid;}updated++;change=1;
   }else unchanged++;
  }
  if(!grow(&wanted,wanted.n+1)){why="Troppi giocatori o memoria insufficiente";goto invalid;}wanted.p[wanted.n++]=p;
 }
 if(result<0){why="Struttura CSV non valida: usa il separatore ; e conserva tutte le colonne";goto invalid;}
 if(wanted.n)qsort(wanted.p,wanted.n,sizeof *wanted.p,person_cmp);
 for(uint32_t i=1;i<wanted.n;i++)if(!person_cmp(wanted.p+i-1,wanted.p+i)){why="Due righe indicano lo stesso giocatore: nessun duplicato viene importato";goto invalid;}
 for(uint32_t i=0;i<base_n;i++)if(!seen[i]){if(!db_delete(&c,source,c.p+i)){why="Memoria insufficiente";goto invalid;}removed++;change=1;}
 for(uint32_t i=0;i<base_ni;i++)if(!issue_seen[i]&&db_orphan(&c,&deleted,c.issues+i)){put32(c.issues[i].state,2);skipped++;change=1;}
 fclose(f);f=NULL;
 if(!change){free(c.p);c.p=wanted.p;c.n=wanted.n;c.cap=wanted.cap;wanted.p=NULL;wanted.n=wanted.cap=0;}
 PolicyResult policy;if(!change){if(!automatic_catalog(&c,&policy)||!reconcile_issues(&c)){why="Pulizia automatica non riuscita";goto invalid;}if(policy.changed){change=1;added+=policy.added;removed+=policy.removed;}}
 if(change){
  if(!db_add_source(&c,source,path)){why="Impossibile registrare la provenienza CSV";goto invalid;}
  if(wanted.p){free(c.p);c.p=wanted.p;c.n=wanted.n;c.cap=wanted.cap;wanted.p=NULL;wanted.n=wanted.cap=0;}
  if(!automatic_catalog(&c,&policy)||!reconcile_issues(&c)){why="Pulizia automatica non riuscita";goto invalid;}added+=policy.added;removed+=policy.removed;
  uint32_t ready;if(!save_catalog(dir,&c,&ready)){why=save_error;goto invalid;}
  unsigned pending=0;DeletedIndex active={0};if(deleted_index(&c,&active)){for(uint32_t i=0;i<c.ni;i++)if(!u32(c.issues[i].state)&&!deleted_person(&active,&c.issues[i].original))pending++;free(active.keys);}
  message(report,room,"CSV riuscito: %u aggiunti, %u aggiornati, %u eliminati.\n%u righe escluse rimosse; %u da correggere. %u giocatori disponibili.\nDatabase locale aggiornato; carriere gia salvate invariate.",added,updated,removed,skipped,pending,ready);ok=1;
  if(!export_catalog_csv(dir,&c)||!export_database_csv(dir,&c)){size_t used=report?strlen(report):0;if(report&&used<room)snprintf(report+used,room-used,"\nCSV non rigenerato: riprova Esporta database CSV.");}
 }else{message(report,room,"CSV letto: 0 aggiunti, 0 aggiornati, 0 eliminati.\n%u righe lette, %u invariate. Nessuna modifica da salvare.\nPer gli errori leggi cosa_correggere e GUIDA-CSV.txt.",rows,unchanged);ok=1;}
 csv_result_file(dir,room?report:NULL);goto done;
invalid:message(report,room,"CSV riga %u: %s.\n0 aggiunti, 0 aggiornati, 0 eliminati: nessuna modifica salvata.",row_line,why?why:"Dati non validi");
done:csv_result_file(dir,room?report:NULL);if(f)fclose(f);free(seen);free(issue_seen);free(issues);free(deleted.keys);catalog_free(&wanted);catalog_free(&c);import_unlock(held);return ok;
}
