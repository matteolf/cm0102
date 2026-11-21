/* Recovery belongs to the native importer and shares its lock and manifest.
 * Only generated source keys are actionable. A CSV never creates an arbitrary
 * player or modifies a career/save. All corrections commit in one generation. */
static void digest_text(const uint8_t *p,char out[65])
{static const char h[]="0123456789abcdef";for(int i=0;i<32;i++){out[2*i]=h[p[i]>>4];out[2*i+1]=h[p[i]&15];}out[64]=0;}
static const unsigned cp1252_extra[32]={0x20ac,0x81,0x201a,0x192,0x201e,0x2026,0x2020,0x2021,0x2c6,0x2030,0x160,0x2039,0x152,0x8d,0x17d,0x8f,0x90,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,0x2dc,0x2122,0x161,0x203a,0x153,0x9d,0x17e,0x178};
static void utf8_text(const uint8_t *p,char out[160])
{
 size_t n=0;for(size_t i=0;i<51&&p[i];i++){
  unsigned v=p[i];if(v>=128&&v<160)v=cp1252_extra[v-128];
  if(v<128)out[n++]=(char)v;else if(v<2048){out[n++]=(char)(192|(v>>6));out[n++]=(char)(128|(v&63));}
  else{out[n++]=(char)(224|(v>>12));out[n++]=(char)(128|((v>>6)&63));out[n++]=(char)(128|(v&63));}
 }out[n]=0;
}
static int from_utf8(const char *s,uint8_t out[52])
{
 size_t n=0;memset(out,0,52);
 while(*s){unsigned v=(unsigned char)*s++;if(v>=128){
  unsigned count=v>=0xe0&&v<=0xef?2:v>=0xc2&&v<=0xdf?1:0;if(!count)return 0;
  v&=count==2?15:31;for(unsigned i=0;i<count;i++){unsigned b=(unsigned char)*s++;if((b&192)!=128)return 0;v=(v<<6)|(b&63);}
  if((count==2&&v<2048)||(count==1&&v<128)||(v>=0xd800&&v<=0xdfff))return 0;
 }
 if(v>=128&&v<160)return 0;
 if(v>255){int found=0;for(int i=0;i<32;i++)if(cp1252_extra[i]==v){v=128u+(unsigned)i;found=1;break;}if(!found)return 0;}
 if(v==61||v==64||v<32||v==127||n>=50)return 0;
 out[n++]=(uint8_t)v;
 }return n!=0;
}
static void birth_text(const Person *p,char out[32])
{
 int y=(int)u16(p->b+188),day=(int)u16(p->b+190),m=1;if(y<1800||day>=365+leap(y)){out[0]=0;return;}
 while(m<12&&day>=mdays(y,m)){day-=mdays(y,m);m++;}snprintf(out,32,"%04d-%02d-%02d",y,m,day+1);
}
static int parse_birth(const char *s,Person *p)
{
 if(strlen(s)!=10)return 0;
 for(int i=0;i<10;i++)if(i!=4&&i!=7&&(s[i]<'0'||s[i]>'9'))return 0;
 int y,m,d;char tail;if(strlen(s)!=10||sscanf(s,"%4d-%2d-%2d%c",&y,&m,&d,&tail)!=3||s[4]!='-'||s[7]!='-'||y<1800||y>9987||m<1||m>12||d<1||d>mdays(y,m))return 0;
 int day=d-1;for(int i=1;i<m;i++)day+=mdays(y,i);put16(p->b+188,(unsigned)y);put16(p->b+190,(unsigned)day);put32(p->b+192,0);return 1;
}
static const char *source_name(const Catalog *c,const uint8_t *digest)
{for(uint32_t i=0;i<c->ns;i++)if(!memcmp(c->meta[i].digest,digest,32))return (const char *)c->meta[i].filename;return "Fonte precedente";}
typedef struct {const char *code,*meaning,*fix;} CsvReason;
static const CsvReason csv_reasons[]={
 {"NAME_MISSING","Cognome mancante/non leggibile","Compila surname (cognome in database.csv); first_name/nome puo restare vuoto. Massimo 50 caratteri CP1252, senza formule."},
 {"BIRTH_DATE_MISSING","Data di nascita assente","Inserisci la data reale completa in formato AAAA-MM-GG: esempio 2005-03-21. Non usare la data della stagione."},
 {"BIRTH_DATE_INVALID","Data di nascita non valida","Correggi anno, mese e giorno; 2001-02-29 non esiste. Leggi i valori originali in source_values."},
 {"BIRTH_DATE_CONFLICT","Le fonti indicano date di nascita diverse","Verifica che si tratti della stessa persona e scegli la data reale. Modifica birth_date: il reimport riconosce e applica la correzione valida automaticamente."},
 {"NATIONALITY_MISSING","Nazionalita mancante o non riconosciuta","Copia il nome esatto di una nazione presente nel catalogo, per esempio England. Non usare sigle o traduzioni inventate."},
 {"NATIONALITY_CONFLICT","Le fonti indicano nazionalita discordanti","Verifica la persona e conferma la nazionalita corretta, usando un valore gia presente nel catalogo."},
 {"CLUB_MISSING","Club di destinazione non riconosciuto","Compila club e club_nation copiando una coppia valida. Per confermare uno svincolato scrivi Svincolato in club e lascia club_nation vuoto. B e C sono club distinti."},
 {"CLUB_AMBIGUOUS","Piu club possibili alla stessa data","Verifica il club reale di ingresso e la sua nazione. Modifica club e club_nation: la correzione valida viene applicata automaticamente, senza scegliere a caso."},
 {"HOMONYM","Stesso nome e cognome per piu record","Confronta date, nazioni e fonti. Se sono duplicati conserva la riga corretta. Se sono persone diverse non unirle o inventare dati."},
 {"IDENTITY_INCOMPLETE","Riferimenti al giocatore incompleti o danneggiati","Correggi il database/ZIP originale: cambiare soltanto il nome non ricostruisce gli attributi mancanti."},
 {"DATABASE_NOT_RECOGNIZED","Versione del database non identificata","Occorrono versione e metadati delle date. Non inventare una data per aggirare il problema; importa uno ZIP riconosciuto o escludi la riga."},
 {"DATABASE_INCOMPLETE","Tabelle del database mancanti o incoerenti","Recupera lo ZIP completo e corretto. Non e un errore risolvibile correggendo il nome di un giocatore."},
 {"ZIP_INVALID","Archivio ZIP non valido o non sicuro","Leggi reason per il dettaglio del parser e usa un archivio integro, senza percorsi o nomi duplicati non validi."},
 {"ZIP_UNREADABLE","File ZIP non leggibile","Controlla che il file esista e sia accessibile; poi riselezionalo."},
 {"OK","Giocatore presente nel catalogo","Modifica i dati per aggiornarlo; togli tutta la riga da database.csv per eliminarlo dal catalogo e dall'intake futuro."}
};
static const CsvReason *csv_reason(const char *code)
{for(unsigned i=0;i<sizeof csv_reasons/sizeof *csv_reasons;i++)if(!strcmp(code,csv_reasons[i].code))return csv_reasons+i;return NULL;}
static const char *remedy(const ImportIssue *v)
{const CsvReason *r=csv_reason((const char *)v->reason);return r?r->fix:"Controlla i dati originali e la provenienza; non scegliere valori a caso.";}
static const char *reason_meaning(const char *code)
{const CsvReason *r=csv_reason(code);return r?r->meaning:code;}
typedef struct {uint8_t *keys;uint32_t n;} DeletedIndex;
static int deleted_index(const Catalog *c,DeletedIndex *d)
{
 memset(d,0,sizeof *d);for(uint32_t i=0;i<c->ni;i++)if(u32(c->issues[i].state)==4)d->n++;
 if(!d->n)return 1;
 d->keys=malloc((size_t)d->n*32);if(!d->keys)return 0;uint32_t j=0;
 for(uint32_t i=0;i<c->ni;i++)if(u32(c->issues[i].state)==4)memcpy(d->keys+32*j++,c->issues[i].corrected.b,32);
 qsort(d->keys,d->n,32,person_cmp);return 1;
}
static int deleted_person(const DeletedIndex *d,const Person *p)
{return d->n&&bsearch(p->b,d->keys,d->n,32,person_cmp)!=NULL;}
static int export_csv_guide(const char *dir)
{
 char path[1800],temp[1800];snprintf(path,sizeof path,"%s/GUIDA-CSV.txt",dir);snprintf(temp,sizeof temp,"%s/GUIDA-CSV.txt.tmp",dir);
 FILE *f=host_fopen(temp,"wb");if(!f)return 0;
 fputs("\xef\xbb\xbfGUIDA CORREZIONI - PACCHETTO CONSOLIDATO\r\n\r\n"
 "correzioni.csv contiene solo gli errori ancora aperti, una proposta per identita.\r\n"
 "Non cambiare identity_key, SHA, ZIP, database o source_id. Le righe cambiate e valide vengono applicate automaticamente.\r\n"
 "Puoi correggere anche original_*: se la proposta e invariata viene usata la correzione originale; altrimenti prevale la proposta.\r\n"
 "Non serve action: le correzioni valide e le proposte complete dei conflitti vengono applicate al reimport.\r\n"
 "I vecchi CSV con action restano leggibili solo per compatibilita.\r\n"
 "Excel mostra ######## quando la colonna della data e stretta: allargala e verifica la data reale, non scrivere ######## nel CSV.\r\n"
 "Date reali AAAA-MM-GG oppure GG/MM/AAAA. Prima del 1980 occorre una identita storica verificata con fine carriera. Nome facoltativo, cognome obbligatorio.\r\n"
 "Club e club_nation entrambi vuoti indicano uno svincolato senza contratto.\r\n"
 "Salva in CSV UTF-8 con separatore ; e usa Reimporta correzioni CSV nel preparatore.\r\n"
 "Il pacchetto conserva profili consolidati e decisioni manuali, non milioni di copie delle fonti.\r\n"
 "Nuovi ZIP aggiornano CA/PA e profili esistenti; solo nuove persone possono aumentare il numero di righe.\r\n"
 "Compatta pacchetto converte il catalogo esistente senza rileggere ZIP. Pulisci file elaborati elimina solo gli obsoleti dopo verifica CRC.\r\n"
 "Gli ZIP originali restano la fonte completa da consultare per i casi dubbi.\r\n\r\n",f);
 for(unsigned i=0;i<sizeof csv_reasons/sizeof *csv_reasons;i++)fprintf(f,"\r\n%s: %s\r\nCosa correggere: %s\r\n",csv_reasons[i].code,csv_reasons[i].meaning,csv_reasons[i].fix);
 int ok=!ferror(f);if(!flush_close(f)||!ok){host_unlink(temp);return 0;}if(host_replace(temp,path)){host_unlink(temp);return 0;}return 1;
}
static void csv_field(FILE *f,const char *s)
{
 /* Prefix formula-like strings with an apostrophe for Excel. The reader removes
  * this escape only for those exact prefixes, including leading whitespace. */
 const char *q=s;while(*q==' '||*q=='\t'||*q=='\r'||*q=='\n')q++;
 fputc('"',f);if(strchr("=+-@",*q)&&*q)fputc('\'',f);
 for(;*s;s++){if(*s=='"')fputc('"',f);fputc((unsigned char)*s,f);}fputc('"',f);
}
static const char csv_header[]="identity_key;source_sha256;source_zip;database;source_id;reason_code;how_to_fix;action;original_first_name;original_surname;original_birth_date;original_nationality;original_club;original_club_nation;first_name;surname;birth_date;nationality;club;club_nation;reason;source_values";
static unsigned issue_count(const Catalog *c,const uint8_t *source,unsigned *rows,unsigned *resolved,const DeletedIndex *deleted)
{
 unsigned pending=0;*rows=*resolved=0;
 for(uint32_t i=0;i<c->ni;i++)if(!memcmp(source,c->issues[i].source,32)){
  if(u32(c->issues[i].id)!=UINT32_MAX)++*rows;
  if(!u32(c->issues[i].state)&&!deleted_person(deleted,&c->issues[i].original))pending++;else if(u32(c->issues[i].state)!=3)++*resolved;
 }return pending;
}
static int export_summary(const char *dir,const Catalog *c)
{
 char path[1800],temp[1800];snprintf(path,sizeof path,"%s/riepilogo.txt",dir);snprintf(temp,sizeof temp,"%s/riepilogo.txt.tmp",dir);
 DeletedIndex deleted;if(!deleted_index(c,&deleted))return 0;
 FILE *f=host_fopen(temp,"wb");if(!f){free(deleted.keys);return 0;}fputs("Importazioni locali - nessun salvataggio modificato\r\n",f);
 for(uint32_t i=0;i<c->ns;i++){
  unsigned rows,resolved,pending=issue_count(c,c->meta[i].digest,&rows,&resolved,&deleted);
  fprintf(f,"%s: %s; %u record giocatore, %u da correggere, %u correzioni/esclusioni confermate\r\n",c->meta[i].filename,pending?"IN PARTE / RIFIUTATO":"COMPLETO",rows,pending,resolved);
  for(uint32_t j=0;j<c->ni;j++)if(!memcmp(c->meta[i].digest,c->issues[j].source,32)&&!u32(c->issues[j].state)&&u32(c->issues[j].id)==UINT32_MAX)
   fprintf(f,"  %s: %s\r\n",c->issues[j].database,c->issues[j].detail);
 }
 free(deleted.keys);
 int ok=!ferror(f);if(!flush_close(f)||!ok){host_unlink(temp);return 0;}if(host_replace(temp,path)){host_unlink(temp);return 0;}return 1;
}
static int export_catalog_csv(const char *dir,const Catalog *c)
{
 char path[1800],temp[1800];snprintf(path,sizeof path,"%s/correzioni.csv",dir);snprintf(temp,sizeof temp,"%s/correzioni.csv.tmp",dir);
 DeletedIndex deleted;if(!deleted_index(c,&deleted))return 0;
 uint8_t *show=NULL;uint32_t *groups=NULL;if(!compact_issues(c,&show,&groups)){free(deleted.keys);return 0;}
 FILE *f=host_fopen(temp,"wb");if(!f){free(show);free(groups);free(deleted.keys);return 0;}fputs("\xef\xbb\xbf",f);char header[1024];snprintf(header,sizeof header,"%s",csv_header);char *act=strstr(header,";action");memmove(act,act+7,strlen(act+7)+1);fprintf(f,"%s\r\n",header);
 for(uint32_t i=0;i<c->ni;i++){
  const ImportIssue *v=c->issues+i;if(u32(v->state)||!show[i]||deleted_person(&deleted,&v->corrected))continue;
  char key[65],sha[65],id[32],values[12][160],explanation[768];digest_text(v->key,key);digest_text(v->source,sha);snprintf(id,sizeof id,"%u",u32(v->id));
  const unsigned offsets[]={32,84,0,300,196,248};
  for(int j=0;j<12;j++){const Person *p=j<6?&v->original:&v->corrected;if(j%6==2)birth_text(p,values[j]);else utf8_text(p->b+offsets[j%6],values[j]);}
  snprintf(explanation,sizeof explanation,"%s%s%s",reason_meaning((char *)v->reason),v->detail[0]&&strcmp((char *)v->detail,(char *)v->reason)?". ":"",v->detail[0]&&strcmp((char *)v->detail,(char *)v->reason)?(char *)v->detail:"");
  if(groups[i]>1){size_t used=strlen(explanation);snprintf(explanation+used,sizeof explanation-used," Gruppo compatto: %u record fonte; proposta con attributi migliori. Le fonti complete restano registrate.",groups[i]);}
  const char *fields[]={key,sha,source_name(c,v->source),(char *)v->database,id,(char *)v->reason,remedy(v),"",values[0],values[1],values[2],values[3],values[4],values[5],values[6],values[7],values[8],values[9],values[10],values[11],explanation,(char *)v->source_values};
  for(int j=0;j<22;j++){if(j==7)continue;if(j)fputc(';',f);csv_field(f,fields[j]);}fputs("\r\n",f);
 }
 free(show);free(groups);free(deleted.keys);
 int ok=!ferror(f);if(!flush_close(f)||!ok){host_unlink(temp);return 0;}
 if(host_replace(temp,path)){host_unlink(temp);return 0;}return export_summary(dir,c)&&export_csv_guide(dir);
}
/* Refresh late conflicts from source snapshots. User corrections are overlays;
 * later ZIP imports cannot erase an accepted correction. */
static int reconcile_issues(Catalog *c)
{
 for(uint32_t i=0;i<c->ni;i++){
  ImportIssue *v=c->issues+i;if(u32(v->state)!=1)continue;
  Person *target=c->n?bsearch(&v->corrected,c->p,c->n,sizeof *c->p,person_cmp):NULL;
  if(target)*target=v->corrected;
 }
 for(uint32_t i=0;i<c->ni;i++){
  ImportIssue *v=c->issues+i;unsigned state=u32(v->state);if(state!=0&&state!=3)continue;
  Person *merged=c->n?bsearch(&v->original,c->p,c->n,sizeof *c->p,person_cmp):NULL;
  if(!merged)continue;
  if(state==3&&(u32(merged->b+444)&REVIEW)){
   put32(v->state,0);snprintf((char *)v->reason,48,"%s",review_reason(u32(merged->b+444)));
   snprintf((char *)v->detail,256,"%s: confrontare le righe originali con lo stesso nome.",v->reason);
  }else if(state==0&&!(u32(merged->b+444)&REVIEW)&&
   (!strcmp((char *)v->reason,"BIRTH_DATE_MISSING")||!strcmp((char *)v->reason,"BIRTH_DATE_INVALID")||!strcmp((char *)v->reason,"BIRTH_DATE_CONFLICT")||!strcmp((char *)v->reason,"CLUB_AMBIGUOUS")||!strcmp((char *)v->reason,"HOMONYM")||!strcmp((char *)v->reason,"NATIONALITY_CONFLICT")))put32(v->state,3);
 }
 DeletedIndex deleted;if(!deleted_index(c,&deleted))return 0;uint32_t out=0;
 for(uint32_t i=0;i<c->n;i++)if(!deleted_person(&deleted,c->p+i))c->p[out++]=c->p[i];
 c->n=out;free(deleted.keys);
 return 1;
}
/* RFC-style quoted fields, CRLF, embedded newlines and strict field counts.
 * Bound each field/record rather than truncating an arbitrarily large report. */
static int csv_row_columns(FILE *f,char fields[][2048],unsigned columns,unsigned *line)
{
 memset(fields,0,columns*2048);int ch=fgetc(f);
 while(ch=='\n'||ch=='\r'){if(ch=='\r'){ch=fgetc(f);if(ch!='\n')return -1;}++*line;ch=fgetc(f);}
 if(ch==EOF)return ferror(f)?-1:0;
 for(int col=0;col<(int)columns;col++){
  size_t n=0;int quoted=ch=='"',closed=0;if(quoted)ch=fgetc(f);
  for(;;){
   if(ch==EOF){if(quoted&&!closed)return -1;break;}
   if(quoted&&!closed&&ch=='"'){int next=fgetc(f);if(next=='"')ch='"';else{closed=1;ch=next;continue;}}
   else if((!quoted||closed)&&(ch==';'||ch=='\r'||ch=='\n'))break;
   else if(closed)return -1;
   if(!ch||n>=2047)return -1;
   if(ch=='\n')++*line;
   fields[col][n++]=(char)ch;ch=fgetc(f);
  }
  char *p=fields[col];if(*p=='\''){const char *q=p+1;while(*q==' '||*q=='\t'||*q=='\r'||*q=='\n')q++;if(*q&&strchr("=+-@",*q))memmove(p,p+1,strlen(p));}
  if(col<(int)columns-1){if(ch!=';')return -1;ch=fgetc(f);}else{
   if(ch==';')return -1;
   if(ch=='\r'){ch=fgetc(f);if(ch!='\n')return -1;}
   if(ch=='\n')++*line;
   return 1;
  }
 }return -1;
}
/* A large correction export must not rescan every catalogue row per player.
 * This index is scoped to one correction transaction and mirrors same_text. */
typedef struct {char **slots;size_t mask;const Catalog *owner;} CsvMappings;
static CsvMappings csv_mappings;
static unsigned csv_key_hash(const char *s){unsigned h=2166136261u;while(*s)h=(h^(unsigned char)*s++)*16777619u;return h;}
static void csv_mapping_end(void)
{
 if(csv_mappings.slots){for(size_t i=0;i<=csv_mappings.mask;i++)free(csv_mappings.slots[i]);free(csv_mappings.slots);}
 memset(&csv_mappings,0,sizeof csv_mappings);
}
static void csv_mapping_key(char out[424],const Person *p,int club)
{
 char a[208],b[208];normalized(a,p->b+(club?196:300));
 if(club){normalized(b,p->b+248);snprintf(out,424,"C:%s|%s",a,b);}else snprintf(out,424,"N:%s",a);
}
static int csv_mapping_put(const char *key)
{
 size_t i=csv_key_hash(key)&csv_mappings.mask;
 while(csv_mappings.slots[i]){if(!strcmp(csv_mappings.slots[i],key))return 1;i=(i+1)&csv_mappings.mask;}
 size_t n=strlen(key)+1;csv_mappings.slots[i]=malloc(n);if(!csv_mappings.slots[i])return 0;memcpy(csv_mappings.slots[i],key,n);return 1;
}
static int csv_mapping_has(const char *key)
{
 size_t i=csv_key_hash(key)&csv_mappings.mask;
 while(csv_mappings.slots[i]){if(!strcmp(csv_mappings.slots[i],key))return 1;i=(i+1)&csv_mappings.mask;}return 0;
}
static int csv_mapping_begin(const Catalog *c)
{
 csv_mapping_end();size_t cap=16;while(cap<4u*((size_t)c->n+c->ni)+1)cap*=2;
 csv_mappings.slots=calloc(cap,sizeof *csv_mappings.slots);if(!csv_mappings.slots)return 0;csv_mappings.mask=cap-1;csv_mappings.owner=c;
 for(unsigned kind=0;kind<2;kind++)for(uint32_t i=0;i<(kind?c->ni:c->n);i++){
  const Person *p=kind?&c->issues[i].original:c->p+i;char key[424];
  if(p->b[300]){csv_mapping_key(key,p,0);if(!csv_mapping_put(key))goto bad;}
  if(p->b[248]){char country[208];normalized(country,p->b+248);snprintf(key,sizeof key,"N:%s",country);if(!csv_mapping_put(key))goto bad;}
  if(p->b[196]&&p->b[248]){csv_mapping_key(key,p,1);if(!csv_mapping_put(key))goto bad;}
 }return 1;
bad:csv_mapping_end();return 0;
}
static int mapping_known(const Catalog *c,const Person *p)
{
 if(csv_mappings.owner==c){char key[424];csv_mapping_key(key,p,0);if(!csv_mapping_has(key))return 0;if(!p->b[196]&&!p->b[248])return 1;csv_mapping_key(key,p,1);return csv_mapping_has(key);}
 int nat=0,club_ok=0;
 for(uint32_t i=0;i<c->n;i++){
  if(same_text(p->b+300,c->p[i].b+300))nat=1;
  if(same_text(p->b+196,c->p[i].b+196)&&same_text(p->b+248,c->p[i].b+248))club_ok=1;
 }
 for(uint32_t i=0;i<c->ni;i++){
  const Person *v=&c->issues[i].original;
  if(v->b[300]&&same_text(p->b+300,v->b+300))nat=1;
  if(v->b[196]&&v->b[248]&&same_text(p->b+196,v->b+196)&&same_text(p->b+248,v->b+248))club_ok=1;
 }
 return nat&&(club_ok||(!p->b[196]&&!p->b[248]));
}
static int mapping_recovered_club(const Catalog *c,const ImportIssue *v,const Person *p)
{
 /* A valid source club can be absent from the player-derived name index (for
  * example a reordered ZIP table whose entire squad was previously excluded).
  * Accept its explicit correction only for a genuinely missing source mapping
  * and two known countries. This does not create or overwrite a game club. */
 const char *raw=strstr((char*)v->source_values,"club_id=");
 if(csv_mappings.owner!=c||v->original.b[196]||v->original.b[248]||!raw||strtol(raw+8,NULL,10)<0||!p->b[196]||!p->b[248])return 0;
 char key[424],country[208];csv_mapping_key(key,p,0);if(!csv_mapping_has(key))return 0;
 normalized(country,p->b+248);snprintf(key,sizeof key,"N:%s",country);return csv_mapping_has(key);
}
typedef struct {uint8_t key[32];uint32_t index;} IssueKey;
static int decode_key(const char *s,uint8_t key[32])
{
 if(strlen(s)!=64)return 0;
 for(int i=0;i<32;i++){
  unsigned a=(unsigned char)s[2*i],b=(unsigned char)s[2*i+1];
  if(a>='0'&&a<='9')a-='0';else if(a>='a'&&a<='f')a=a-'a'+10;else return 0;
  if(b>='0'&&b<='9')b-='0';else if(b>='a'&&b<='f')b=b-'a'+10;else return 0;
  key[i]=(uint8_t)((a<<4)|b);
 }return 1;
}
#include "player_import_database_csv.inc"
/* Consolidation can remove an old error row after its player was recovered by
 * another source. An authentic old row is a read-only acknowledgement, never
 * authorization to overwrite the consolidated player. Fabricated keys fail. */
static int csv_consolidated_row(const Catalog *c,char fields[22][2048],const uint8_t key[32])
{
 uint8_t source[32],expected[32],sid[4];if(!decode_key(fields[1],source))return 0;
 int known=0;for(uint32_t i=0;i<c->ns;i++)if(!memcmp(source,c->sources+32*i,32)){known=1;break;}if(!known)return 0;
 if(!*fields[4])return 0;for(const char *p=fields[4];*p;p++)if(*p<'0'||*p>'9')return 0;
 char *end;errno=0;unsigned long long id=strtoull(fields[4],&end,10);if(errno||*end||id>UINT32_MAX)return 0;put32(sid,(uint32_t)id);
 SeasonsSha sha;seasons_sha_init(&sha);seasons_sha_update(&sha,source,32);seasons_sha_update(&sha,fields[3],strlen(fields[3]));seasons_sha_update(&sha,sid,4);hex_digest(&sha,expected);
 if(memcmp(expected,key,32))return 0;
 Person p={0};if((fields[14][0]&&!from_utf8(fields[14],p.b+32))||!from_utf8(fields[15],p.b+84)||!db_birth(fields[16],&p)||!from_utf8(fields[17],p.b+300)||!identity(&p))return 2;
 Person *target=c->n?bsearch(&p,c->p,c->n,sizeof p,person_cmp):NULL;
 if(!target&&!p.b[32]&&name_identity(&p,p.b))target=c->n?bsearch(&p,c->p,c->n,sizeof p,person_cmp):NULL;
 return target&&!(u32(target->b+444)&REVIEW)&&usable_birth(target)&&!memcmp(target->b+188,p.b+188,4)&&same_text(target->b+300,p.b+300)?1:2;
}

/* Preserve exactly what the user selected, even when it is the generated CSV
 * that will be replaced by the next error report. Import the immutable copy. */
#include <fcntl.h>
static int csv_input_backup(const char *input,char *backup,size_t room)
{
 char dir[1600],folder_path[1800];if(!folder(dir,sizeof dir)||!mkdirs(dir))return 0;
 snprintf(folder_path,sizeof folder_path,"%s/CSVBackup",dir);if(!mkdirs(folder_path))return 0;
 FILE *in=host_fopen(input,"rb");if(!in)return 0;int fd=-1;
 for(unsigned attempt=0;attempt<100;attempt++){
  if((size_t)snprintf(backup,room,"%s/input-%016llx.csv",folder_path,(unsigned long long)(host_unix_time_us()+attempt))>=room)break;
  fd=host_open(backup,O_CREAT|O_EXCL|O_WRONLY,0600);if(fd>=0)break;if(errno!=EEXIST)break;
 }
 if(fd<0){fclose(in);return 0;}host_close(fd);FILE *out=host_fopen(backup,"wb");if(!out){fclose(in);host_unlink(backup);return 0;}
 uint8_t block[65536];size_t n;int ok=1;
 while((n=fread(block,1,sizeof block,in)))if(fwrite(block,1,n,out)!=n){ok=0;break;}
 if(ferror(in))ok=0;fclose(in);if(!flush_close(out))ok=0;if(!ok)host_unlink(backup);return ok;
}
static int csv_field_matches(const Person *p,unsigned field,const char *text)
{
 static const unsigned offsets[]={32,84,0,300,196,248};char value[160];
 if(field==2){birth_text(p,value);if(!strcmp(value,text))return 1;Person date=*p;return db_birth(text,&date)&&!memcmp(date.b+188,p->b+188,4);}
 utf8_text(p->b+offsets[field],value);return !strcmp(value,text);
}
static int csv_fields_match(const Person *p,char fields[22][2048],unsigned first)
{
 for(unsigned i=0;i<6;i++)if(!csv_field_matches(p,i,fields[first+i]))return 0;return 1;
}
static int import_csv_snapshot(const char *path,char *report,size_t room)
{
 if(report&&room)*report=0;
 FILE *probe=host_fopen(path,"rb");if(probe){char first[128]={0};fgets(first,sizeof first,probe);fclose(probe);const char *p=first;if(!memcmp(p,"\xef\xbb\xbf",3))p+=3;if(!strncmp(p,"#CM0102_DATABASE_CSV_V1;",23))return import_database_csv(path,report,room);}

 char dir[1600],lock[1800];Catalog c={0},staged={0};int ok=0;uint8_t *seen=NULL;FILE *f=NULL;unsigned line=1,changed=0,added=0,updated=0,skipped=0,pending=0,consolidated=0;char first_error[512]={0},date_error[256];const char *why="Intestazione o struttura CSV non valida";DeletedIndex deleted={0};IssueKey *keys=NULL;
 if(!folder(dir,sizeof dir)||!mkdirs(dir))return 0;
 snprintf(lock,sizeof lock,"%s/import.lock",dir);intptr_t held=import_lock(lock);if(held==-1){message(report,room,"Importazione gia in corso.");return 0;}
 if(!load_catalog(dir,&c)){message(report,room,"Catalogo danneggiato: nessuna modifica.");goto done;}
 if(!deleted_index(&c,&deleted))goto done;
 f=host_fopen(path,"rb");if(!f){message(report,room,"Impossibile aprire il CSV.");goto done;}
 unsigned char bom[3];if(fread(bom,1,3,f)!=3)goto invalid;if(memcmp(bom,"\xef\xbb\xbf",3)&&fseek(f,0,SEEK_SET))goto invalid;
 char header[1024];if(!fgets(header,sizeof header,f))goto invalid;header[strcspn(header,"\r\n")]=0;int legacy_columns=0;
 if(strcmp(header,csv_header)){
  char old_header[1024];snprintf(old_header,sizeof old_header,"%s",csv_header);char *a=strstr(old_header,";action");memmove(a,a+7,strlen(a+7)+1);
  if(strcmp(header,old_header))goto invalid;legacy_columns=1;
 }line=2;
 seen=calloc(c.ni?c.ni:1,1);keys=malloc((size_t)(c.ni?c.ni:1)*sizeof *keys);if(!seen||!keys)goto done;
 for(uint32_t i=0;i<c.ni;i++){memcpy(keys[i].key,c.issues[i].key,32);keys[i].index=i;}
 qsort(keys,c.ni,sizeof *keys,person_cmp);
 if(!csv_mapping_begin(&c))goto done;
 char fields[22][2048];int result;
 while((result=csv_row_columns(f,fields,legacy_columns?21:22,&line))>0){
  if(legacy_columns){for(int j=21;j>7;j--)memcpy(fields[j],fields[j-1],sizeof fields[j]);fields[7][0]=0;}
  why="Chiave sconosciuta o duplicata: non modificare identity_key";
  char sha[65],id[32];uint8_t key[32];if(!decode_key(fields[0],key))goto invalid;
  IssueKey *entry=bsearch(key,keys,c.ni,sizeof *keys,person_cmp);
  if(!entry){
   int existing=csv_consolidated_row(&c,fields,key);if(!existing)goto invalid;
   if(existing==1){consolidated++;continue;}
   pending++;if(!*first_error)snprintf(first_error,sizeof first_error,"CSV riga %u: riga autentica ma obsoleta; usa Esporta CSV per i dati correnti",line>2?line-1:line);continue;
  }
  uint32_t index=entry->index;
  if(index==c.ni||seen[index]++)goto invalid;
  ImportIssue *v=c.issues+index;
  digest_text(v->source,sha);snprintf(id,sizeof id,"%u",u32(v->id));
  why="Provenienza modificata: conserva source_sha256, database e source_id";
  if(strcmp(sha,fields[1])||strcmp((char *)v->database,fields[3])||strcmp(id,fields[4]))goto invalid;
  int automatic=!fields[7][0];
  /* Accept edits made in either visible column group. An explicitly changed
   * proposal wins; otherwise use a changed original cell as the proposal.
   * Locale-only date formatting is not a change. Keys/provenance stay guarded. */
  for(unsigned j=0;j<6;j++)if(!csv_field_matches(&v->original,j,fields[8+j])&&csv_field_matches(&v->corrected,j,fields[14+j]))
   memcpy(fields[14+j],fields[8+j],sizeof fields[14+j]);
  int review_proposal=!strcmp((char*)v->reason,"BIRTH_DATE_CONFLICT")||!strcmp((char*)v->reason,"NATIONALITY_CONFLICT")||!strcmp((char*)v->reason,"CLUB_AMBIGUOUS")||!strcmp((char*)v->reason,"NAME_MISSING")||(!strcmp((char*)v->reason,"CLUB_MISSING")&&!fields[18][0]&&!fields[19][0]&&(strstr((char*)v->source_values,"club_id=-1;")||strstr((char*)v->source_values,"club_id=-2;")));
  if(automatic&&csv_fields_match(&v->corrected,fields,14)&&(u32(v->state)||!review_proposal))continue;
  why="Giocatore eliminato dal catalogo: non viene ripristinato dal CSV delle correzioni";if(deleted_person(&deleted,&v->original))goto invalid;
  if(u32(v->state)){
   if(csv_fields_match(&v->corrected,fields,14))continue;
   why="File obsoleto: usa il CSV corrente per non sovrascrivere correzioni gia salvate";goto invalid;
  }
  if(!strcmp(fields[7],"skip")){
   Person group=v->corrected;int grouped=identity(&group);put32(v->state,2);changed++;skipped++;
   if(grouped)for(uint32_t j=0;j<c.ni;j++)if(!u32(c.issues[j].state)){
    Person candidate=c.issues[j].corrected;if(identity(&candidate)&&!person_cmp(&group,&candidate))put32(c.issues[j].state,2);
   }continue;
  }
  why="action non valida: apply, replace_review oppure skip";
  int replace=!strcmp(fields[7],"replace_review");if(!automatic&&strcmp(fields[7],"apply")&&!replace)goto invalid;
  why=remedy(v);
  if(!u32(v->recoverable)||u32(v->id)==UINT32_MAX||!strcmp((char *)v->reason,"DATABASE_NOT_RECOGNIZED")||!strcmp((char *)v->reason,"IDENTITY_INCOMPLETE"))goto row_invalid;
  why="Nome, cognome, data AAAA-MM-GG o coppia club/nazione non validi: consulta how_to_fix e GUIDA-CSV.txt";
  Person p=v->original;
  why="first_name non valido o mancante: massimo 50 caratteri CP1252, senza formule";if(fields[14][0]&&!from_utf8(fields[14],p.b+32))goto row_invalid;
  if(!fields[14][0])memset(p.b+32,0,52);
  why="surname non valido o mancante: massimo 50 caratteri CP1252, senza formule";if(!from_utf8(fields[15],p.b+84))goto row_invalid;
  if(!db_birth(fields[16],&p)){snprintf(date_error,sizeof date_error,"birth_date non valida: '%.*s'. Usa AAAA-MM-GG oppure GG/MM/AAAA; la riga resta da correggere se manca la data reale",100,fields[16]);why=date_error;goto row_invalid;}
  why="Nati prima del 01-01-1980: occorre una identita storica verificata con fine carriera";if(!gold_intake_birth_allowed(p.b))goto row_invalid;
  why="nationality mancante o non leggibile";if(!from_utf8(fields[17],p.b+300))goto row_invalid;
  int explicit_free=!fields[19][0]&&(!strcasecmp(fields[18],"Svincolato")||!strcasecmp(fields[18],"Free agent"));
  why="club e club_nation mancanti o non leggibili";if(explicit_free||(!fields[18][0]&&!fields[19][0])){memset(p.b+196,0,104);p.b[430]='F';p.b[431]='A';}else if(!from_utf8(fields[18],p.b+196)||!from_utf8(fields[19],p.b+248))goto row_invalid;
  why="Nome/cognome non validi oppure nazione/coppia club-nazione non presenti nel catalogo";if(!identity(&p)||(!mapping_known(&c,&p)&&!mapping_recovered_club(&c,v,&p)))goto row_invalid;
  unsigned year=u16(p.b+188),snap=u32(p.b+432)/10000;if(snap&&(year>snap||snap-year>100))goto row_invalid;
  unsigned flags=(!p.b[196]&&!p.b[248])?FREE_AGENT:(u32(p.b+444)&CAREER);
  if(!(flags&FREE_AGENT))p.b[430]=p.b[431]=0;
  if((flags&CAREER)&&u32(p.b+436)<u16(p.b+188)+5u)goto row_invalid;
  put32(p.b+444,flags);
  Person *target=c.n?bsearch(&p,c.p,c.n,sizeof *c.p,person_cmp):NULL;
  if(!target&&!p.b[32]&&!strcmp((char*)v->reason,"NAME_MISSING")){
   Person legacy=p;if(name_identity(&p,legacy.b)){
    Person *prior=c.n?bsearch(&legacy,c.p,c.n,sizeof *c.p,person_cmp):NULL;
    if(prior&&usable_birth(prior)&&!memcmp(prior->b+188,p.b+188,4)&&same_text(prior->b+300,p.b+300))target=prior;
   }
  }
  if(!target)for(uint32_t j=0;j<staged.n;j++)if(!person_cmp(&p,staged.p+j)){target=staged.p+j;break;}
  if(target&&!strcmp((char*)v->reason,"NAME_MISSING")&&
     (memcmp(target->b+188,p.b+188,4)||!same_text(target->b+300,p.b+300))){
   /* Real full-name homonyms, e.g. French Ismael Kone (1988) and Canadian
    * Ismael Kone (2002), remain two people. Never overwrite either one. */
   if(!qualified_identity(&p,p.b))goto row_invalid;
   target=c.n?bsearch(&p,c.p,c.n,sizeof *c.p,person_cmp):NULL;
   if(!target)for(uint32_t j=0;j<staged.n;j++)if(!person_cmp(&p,staged.p+j)){target=staged.p+j;break;}
  }
  if(target){
   why="La correzione collide con un'altra identita: conserva nome/cognome originali o verifica l'omonimia";
   if(memcmp(target->b,v->original.b,32)&&memcmp(target->b,v->corrected.b,32)){
    /* A repaired missing surname can identify an already imported person.
     * Record the source association, but never overwrite the existing player. */
    if(!usable_birth(target)||memcmp(target->b+188,p.b+188,4)||!same_text(target->b+300,p.b+300))goto row_invalid;
    if(!strcmp((char*)v->reason,"NAME_MISSING")){v->corrected=*target;put32(v->state,1);changed++;continue;}
    char before[208],after[208],repeated[416];normalized(before,v->original.b+32);normalized(after,p.b+32);snprintf(repeated,sizeof repeated,"%s%s",after,after);
    if(!(gold_lamine_record(v->original.b)&&gold_lamine_record(p.b))&&(strcmp((char*)v->reason,"CLUB_AMBIGUOUS")||!same_text(v->original.b+84,p.b+84)||strcmp(before,repeated)))goto row_invalid;
    /* Exact repeated-given-name cleanup plus an explicit club selection. */
   }
   /* Update editable identity fields without replacing the selected CA/PA,
    * attributes or source career with an older issue's raw source record. */
   Person merged=*target;
   memcpy(merged.b+32,p.b+32,104);memcpy(merged.b+188,p.b+188,8);
   memcpy(merged.b+196,p.b+196,156);
   unsigned merged_flags=u32(merged.b+444)&~REVIEW;
   if(!p.b[196]&&!p.b[248]){merged_flags=(merged_flags&~CAREER)|FREE_AGENT;merged.b[430]='F';merged.b[431]='A';}
   else{merged_flags&=~FREE_AGENT;merged.b[430]=merged.b[431]=0;}
   put32(merged.b+444,merged_flags);p=merged;*target=p;updated++;
  }else{
   if(!grow(&staged,staged.n+1))goto done;
   staged.p[staged.n++]=p;added++;
  }
  v->corrected=p;put32(v->state,1);changed++;
  continue;
row_invalid:
  pending++;fprintf(stderr,"recomp: CSV riga %u non applicata: %s\n",line>2?line-1:line,why);
  if(!*first_error)snprintf(first_error,sizeof first_error,"CSV riga %u: %s",line>2?line-1:line,why);
 }

 if(result<0)goto invalid;
 if(f){fclose(f);f=NULL;}
 if(!changed){if(pending){message(report,room,"%s. %u righe ancora non valide; nessuna modifica salvata.",first_error,pending);goto done;}message(report,room,"CSV letto: 0 aggiunti, 0 aggiornati, 0 eliminati. %u righe gia consolidate, nessuna sovrascrittura.",consolidated);ok=1;goto done;}
 if(staged.n){if(!grow(&c,c.n+staged.n))goto done;memcpy(c.p+c.n,staged.p,(size_t)staged.n*sizeof *c.p);c.n+=staged.n;qsort(c.p,c.n,sizeof *c.p,person_cmp);}
 uint32_t ready;if(!save_catalog(dir,&c,&ready)){message(report,room,"Scrittura fallita: %s\nCatalogo e database precedenti conservati.",save_error);goto done;}
 message(report,room,"CSV riuscito: %u aggiunti, %u aggiornati, 0 eliminati. %u esclusioni confermate; %u giocatori disponibili; %u righe gia consolidate, %u righe ancora non valide. File dei salvataggi invariati; i mancanti saranno verificati dal gioco dopo il caricamento.",added,updated,skipped,ready,consolidated,pending);ok=1;
 if(!export_catalog_csv(dir,&c))message(report,room,"Correzioni salvate. CSV non aggiornato: riprova Esporta CSV.");
 goto done;
invalid:message(report,room,"CSV riga %u: %s. 0 aggiunti, 0 aggiornati, 0 eliminati: nessuna modifica salvata.",line>2?line-1:line,why);
done:csv_result_file(dir,room?report:NULL);if(f)fclose(f);free(seen);free(keys);free(deleted.keys);csv_mapping_end();catalog_free(&staged);catalog_free(&c);import_unlock(held);return ok;
}
int player_import_csv(const char *path,char *report,size_t room)
{
 char backup[2200];
 if(!csv_input_backup(path,backup,sizeof backup)){message(report,room,"Impossibile conservare una copia del CSV selezionato. Nessuna modifica: chiudi Excel e controlla spazio e permessi.");return 0;}
 fprintf(stderr,"recomp: CSV selezionato conservato in %s\n",backup);
 int ok=import_csv_snapshot(backup,report,room);
 size_t n=report&&room?strlen(report):0;if(report&&n<room)snprintf(report+n,room-n,"\nCopia del CSV selezionato: %s",backup);
 return ok;
}
int player_import_export_csv(char *report,size_t room)
{
 char dir[1600],lock[1800];Catalog c={0};if(!folder(dir,sizeof dir)||!mkdirs(dir))return 0;
 snprintf(lock,sizeof lock,"%s/import.lock",dir);intptr_t held=import_lock(lock);if(held==-1){message(report,room,"Importazione gia in corso.");return 0;}
 save_error[0]=0;int ok=load_catalog(dir,&c);PolicyResult policy={0};uint32_t ready;
 if(ok)ok=automatic_catalog(&c,&policy)&&reconcile_issues(&c);
 if(ok&&policy.changed)ok=save_catalog(dir,&c,&ready);
 if(ok)ok=export_catalog_csv(dir,&c)&&export_database_csv(dir,&c);
 message(report,room,ok?"CSV esportati in %s\nModifica database.csv: righe tolte = eliminazioni, righe nuovo = aggiunte.\nGUIDA-CSV.txt spiega errori e correzioni; correzioni.csv conserva il report ZIP.":"Impossibile esportare il CSV da %s.",dir);
 if(!ok&&save_error[0])message(report,room,"Esportazione non salvata: %s\nCatalogo precedente conservato.",save_error);
 catalog_free(&c);import_unlock(held);return ok;
}
int player_import_folder(char *out,size_t room){return folder(out,room);}
void player_import_history(char *out,size_t room)
{
 if(!out||!room)return;
 out[0]=0;char dir[1600];Catalog c={0};
 if(!folder(dir,sizeof dir)||!load_catalog(dir,&c)){message(out,room,"Storico non disponibile.");return;}
 DeletedIndex deleted;if(!deleted_index(&c,&deleted)){catalog_free(&c);return;}
 size_t used=0;
 if(c.old_policy)used=(size_t)snprintf(out,room,"Catalogo precedente: riseleziona ZIP per recuperare gli esclusi.\n");
 for(int partial=0;partial<2;partial++){
  if(used<room)used+=(size_t)snprintf(out+used,room-used,"%s\n",partial?"In parte - da correggere":"Importati completamente");
  unsigned shown=0;
  for(uint32_t i=0;i<c.ns;i++){
   unsigned pending=0;for(uint32_t j=0;j<c.ni;j++)if(!memcmp(c.meta[i].digest,c.issues[j].source,32)&&!u32(c.issues[j].state)&&!deleted_person(&deleted,&c.issues[j].original))pending++;
   if((pending!=0)!=partial)continue;
   shown++;
   if(used<room)used+=(size_t)snprintf(out+used,room-used,"%.65s: %u da correggere\n",c.meta[i].filename,pending);
  }
  if(!shown&&used<room)used+=(size_t)snprintf(out+used,room-used,"Nessuno ZIP\n");
 }
 free(deleted.keys);catalog_free(&c);
}

/* Only files owned by the import subsystem, including its retained previous
 * generation. No catalogue load, no ZIP scan and no career/save modification. */
static int compact_name(const char *name)
{
 if(!strcmp(name,"database.csv")||!strcmp(name,"correzioni.csv")||!strcmp(name,"riepilogo.txt")||!strcmp(name,"GUIDA-CSV.txt")||!strcmp(name,"risultato-CSV.txt"))return 1;
 if(strlen(name)!=28)return 0;
 if(!((!strncmp(name,"catalog-",8)&&!strcmp(name+24,".dat"))||(!strncmp(name,"players-",8)&&!strcmp(name+24,".bin"))))return 0;
 for(unsigned i=8;i<24;i++)if(!((name[i]>='0'&&name[i]<='9')||(name[i]>='a'&&name[i]<='f')))return 0;
 return 1;
}
int player_import_compact(char *report,size_t room)
{
 char dir[1600],lock[1800];if(!folder(dir,sizeof dir)||!mkdirs(dir)){message(report,room,"Cartella importazioni non accessibile.");return 0;}
 snprintf(lock,sizeof lock,"%s/import.lock",dir);intptr_t held=import_lock(lock);if(held==-1){message(report,room,"Importazione gia in corso: riprova al termine.");return 0;}
 HostDir *entries=host_opendir(dir);if(!entries){import_unlock(held);message(report,room,"Impossibile leggere la cartella importazioni.");return 0;}
 const char *name;unsigned found=0,compressed=0,unsupported=0,failed=0;uint64_t before=0,after=0;char first_error[260]="";
 while((name=host_readdir(entries)))if(compact_name(name)){
  char path[1800];HostStat st;if((size_t)snprintf(path,sizeof path,"%s/%s",dir,name)>=sizeof path||host_stat(path,&st)||st.is_dir)continue;
  found++;uint64_t a=0,b=0;int result=host_compress_file(path,&a,&b);
  if(result>0){compressed++;before+=a;after+=b;}
  else if(!result)unsupported++;
  else {failed++;if(!*first_error)snprintf(first_error,sizeof first_error,"%s",name);}
 }
 host_closedir(entries);import_unlock(held);
 if(!found){message(report,room,"Nessun catalogo o CSV da comprimere. Importa prima i giocatori.");return 1;}
 if(!compressed&&!failed){message(report,room,"Compressione non disponibile su questo disco. Occorre un volume Windows NTFS compatibile. File conservati integralmente.");return 0;}
 double mib=1024.0*1024.0;uint64_t saved=before>after?before-after:0;
 message(report,room,"Riduzione spazio: %u file compressi, %.1f MiB liberati.\nSpazio su disco: %.1f -> %.1f MiB.\n%u non supportati, %u non completati.\nLa colonna Dimensione di Windows resta invariata: controlla Dimensioni su disco. Catalogo e backup conservati.%s%s",compressed,(double)saved/mib,(double)before/mib,(double)after/mib,unsupported,failed,*first_error?"\nFile non completato: ":"",first_error);
 return !failed&&!unsupported;
}

int player_import_prepare_catalog(char *report,size_t room)
{
 char dir[1600],lock[1800];Catalog c={0};if(!folder(dir,sizeof dir)||!mkdirs(dir)){message(report,room,"Cartella importazioni non accessibile.");return 0;}
 snprintf(lock,sizeof lock,"%s/import.lock",dir);intptr_t held=import_lock(lock);if(held==-1){message(report,room,"Importazione gia in corso.");return 0;}
 int ok=0;uint32_t ready=0;PolicyResult policy;
 if(!load_catalog(dir,&c)){message(report,room,"Catalogo non leggibile: nessuna pulizia applicata.");goto done;}
 if(!c.ns&&!c.n&&!c.ni){message(report,room,"Importa gli ZIP prima di preparare il database.");goto done;}
 uint32_t before=c.n,records=c.ni;
 if(!automatic_catalog(&c,&policy)||!reconcile_issues(&c)){message(report,room,"Pulizia non completata: catalogo precedente conservato.");goto done;}
 if(policy.changed||!valid_pack(&c)){
  if(!save_catalog(dir,&c,&ready)){message(report,room,"Pulizia non salvata: %s",save_error);goto done;}
 }else for(uint32_t i=0;i<c.n;i++)if(!(u32(c.p[i].b+444)&REVIEW))ready++;
 if(!export_catalog_csv(dir,&c)){message(report,room,"Catalogo pulito e salvato; CSV non aggiornati: riprova la preparazione.");goto done;}
 message(report,room,"Pulizia: %u persone e %u record esclusi rimossi; %u disponibili. Nascita dal 01-01-1980 oppure identita storica verificata con fine carriera.",before>c.n?before-c.n:0,records>c.ni?records-c.ni:0,ready);ok=1;
done:catalog_free(&c);import_unlock(held);return ok;
}
