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
 int y=(int)u16(p->b+188),day=(int)u16(p->b+190),m=1;if(y<1901||day>=365+leap(y)){out[0]=0;return;}
 while(m<12&&day>=mdays(y,m)){day-=mdays(y,m);m++;}snprintf(out,32,"%04d-%02d-%02d",y,m,day+1);
}
static int parse_birth(const char *s,Person *p)
{
 if(strlen(s)!=10)return 0;
 for(int i=0;i<10;i++)if(i!=4&&i!=7&&(s[i]<'0'||s[i]>'9'))return 0;
 int y,m,d;char tail;if(strlen(s)!=10||sscanf(s,"%4d-%2d-%2d%c",&y,&m,&d,&tail)!=3||s[4]!='-'||s[7]!='-'||y<1901||y>9987||m<1||m>12||d<1||d>mdays(y,m))return 0;
 int day=d-1;for(int i=1;i<m;i++)day+=mdays(y,i);put16(p->b+188,(unsigned)y);put16(p->b+190,(unsigned)day);put32(p->b+192,0);return 1;
}
static const char *source_name(const Catalog *c,const uint8_t *digest)
{for(uint32_t i=0;i<c->ns;i++)if(!memcmp(c->meta[i].digest,digest,32))return (const char *)c->meta[i].filename;return "Fonte precedente";}
static const char *remedy(const ImportIssue *v)
{
 if(!strcmp((char *)v->reason,"DATABASE_NOT_RECOGNIZED"))return "Identificare versione e metadati del database; usare skip per escludere deliberatamente.";
 if(u32(v->id)==UINT32_MAX)return "Correggere lo ZIP e importare il nuovo archivio; skip per ignorare.";
 return "Correggere nome, cognome, data ISO, nazione e club; action=apply. Per identita in revisione: replace_review. skip per ignorare.";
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
static unsigned issue_count(const Catalog *c,const uint8_t *source,unsigned *rows,unsigned *resolved)
{
 unsigned pending=0;*rows=*resolved=0;
 for(uint32_t i=0;i<c->ni;i++)if(!memcmp(source,c->issues[i].source,32)){
  if(u32(c->issues[i].id)!=UINT32_MAX)++*rows;
  if(!u32(c->issues[i].state))pending++;else if(u32(c->issues[i].state)!=3)++*resolved;
 }return pending;
}
static int export_summary(const char *dir,const Catalog *c)
{
 char path[1800],temp[1800];snprintf(path,sizeof path,"%s/riepilogo.txt",dir);snprintf(temp,sizeof temp,"%s/riepilogo.txt.tmp",dir);
 FILE *f=host_fopen(temp,"wb");if(!f)return 0;fputs("Importazioni locali - nessun salvataggio modificato\r\n",f);
 for(uint32_t i=0;i<c->ns;i++){
  unsigned rows,resolved,pending=issue_count(c,c->meta[i].digest,&rows,&resolved);
  fprintf(f,"%s: %s; %u record giocatore, %u da correggere, %u correzioni/esclusioni confermate\r\n",c->meta[i].filename,pending?"IN PARTE / RIFIUTATO":"COMPLETO",rows,pending,resolved);
  for(uint32_t j=0;j<c->ni;j++)if(!memcmp(c->meta[i].digest,c->issues[j].source,32)&&!u32(c->issues[j].state)&&u32(c->issues[j].id)==UINT32_MAX)
   fprintf(f,"  %s: %s\r\n",c->issues[j].database,c->issues[j].detail);
 }
 int ok=!ferror(f);if(!flush_close(f)||!ok){host_unlink(temp);return 0;}if(host_replace(temp,path)){host_unlink(temp);return 0;}return 1;
}
static int export_catalog_csv(const char *dir,const Catalog *c)
{
 char path[1800],temp[1800];snprintf(path,sizeof path,"%s/correzioni.csv",dir);snprintf(temp,sizeof temp,"%s/correzioni.csv.tmp",dir);
 FILE *f=host_fopen(temp,"wb");if(!f)return 0;fputs("\xef\xbb\xbf",f);fprintf(f,"%s\r\n",csv_header);
 for(uint32_t i=0;i<c->ni;i++){
  const ImportIssue *v=c->issues+i;if(u32(v->state))continue;
  char key[65],sha[65],id[32],values[12][160];digest_text(v->key,key);digest_text(v->source,sha);snprintf(id,sizeof id,"%u",u32(v->id));
  const unsigned offsets[]={32,84,0,300,196,248};
  for(int j=0;j<12;j++){const Person *p=j<6?&v->original:&v->corrected;if(j%6==2)birth_text(p,values[j]);else utf8_text(p->b+offsets[j%6],values[j]);}
  const char *fields[]={key,sha,source_name(c,v->source),(char *)v->database,id,(char *)v->reason,remedy(v),"",values[0],values[1],values[2],values[3],values[4],values[5],values[6],values[7],values[8],values[9],values[10],values[11],(char *)v->detail,(char *)v->source_values};
  for(int j=0;j<22;j++){if(j)fputc(';',f);csv_field(f,fields[j]);}fputs("\r\n",f);
 }
 int ok=!ferror(f);if(!flush_close(f)||!ok){host_unlink(temp);return 0;}
 if(host_replace(temp,path)){host_unlink(temp);return 0;}return export_summary(dir,c);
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
   (!strcmp((char *)v->reason,"BIRTH_DATE_MISSING")||!strcmp((char *)v->reason,"BIRTH_DATE_INVALID")||!strcmp((char *)v->reason,"BIRTH_DATE_CONFLICT")||!strcmp((char *)v->reason,"CLUB_AMBIGUOUS")||!strcmp((char *)v->reason,"HOMONYM")))put32(v->state,3);
 }
 return 1;
}
/* RFC-style quoted fields, CRLF, embedded newlines and strict field counts.
 * Bound each field/record rather than truncating an arbitrarily large report. */
static int csv_row(FILE *f,char fields[22][2048],unsigned *line)
{
 memset(fields,0,22*2048);int ch=fgetc(f);if(ch==EOF)return ferror(f)?-1:0;
 for(int col=0;col<22;col++){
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
  if(col<21){if(ch!=';')return -1;ch=fgetc(f);}else{
   if(ch==';')return -1;
   if(ch=='\r'){ch=fgetc(f);if(ch!='\n')return -1;}
   if(ch=='\n')++*line;
   return 1;
  }
 }return -1;
}
static int mapping_known(const Catalog *c,const Person *p)
{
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
 return nat&&club_ok;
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
int player_import_csv(const char *path,char *report,size_t room)
{
 char dir[1600],lock[1800];Catalog c={0};int ok=0;uint8_t *seen=NULL;FILE *f=NULL;unsigned line=1,changed=0;IssueKey *keys=NULL;
 if(!folder(dir,sizeof dir)||!mkdirs(dir))return 0;
 snprintf(lock,sizeof lock,"%s/import.lock",dir);intptr_t held=import_lock(lock);if(held==-1){message(report,room,"Importazione gia in corso.");return 0;}
 if(!load_catalog(dir,&c)){message(report,room,"Catalogo danneggiato: nessuna modifica.");goto done;}
 f=host_fopen(path,"rb");if(!f){message(report,room,"Impossibile aprire il CSV.");goto done;}
 unsigned char bom[3];if(fread(bom,1,3,f)!=3)goto invalid;if(memcmp(bom,"\xef\xbb\xbf",3)&&fseek(f,0,SEEK_SET))goto invalid;
 char header[1024];if(!fgets(header,sizeof header,f))goto invalid;header[strcspn(header,"\r\n")]=0;if(strcmp(header,csv_header))goto invalid;line=2;
 seen=calloc(c.ni?c.ni:1,1);keys=malloc((size_t)(c.ni?c.ni:1)*sizeof *keys);if(!seen||!keys)goto done;
 for(uint32_t i=0;i<c.ni;i++){memcpy(keys[i].key,c.issues[i].key,32);keys[i].index=i;}
 qsort(keys,c.ni,sizeof *keys,person_cmp);
 char fields[22][2048];int result;
 while((result=csv_row(f,fields,&line))>0){
  char sha[65],id[32];uint8_t key[32];if(!decode_key(fields[0],key))goto invalid;
  IssueKey *entry=bsearch(key,keys,c.ni,sizeof *keys,person_cmp);if(!entry)goto invalid;
  uint32_t index=entry->index;
  if(index==c.ni||seen[index]++)goto invalid;
  ImportIssue *v=c.issues+index;
  digest_text(v->source,sha);snprintf(id,sizeof id,"%u",u32(v->id));
  if(strcmp(sha,fields[1])||strcmp((char *)v->database,fields[3])||strcmp(id,fields[4]))goto invalid;
  if(!fields[7][0])continue;
  if(u32(v->state))goto invalid; /* stale file cannot overwrite newer corrections */
  if(!strcmp(fields[7],"skip")){put32(v->state,2);changed++;continue;}
  int replace=!strcmp(fields[7],"replace_review");if(strcmp(fields[7],"apply")&&!replace)goto invalid;
  if(!u32(v->recoverable)||u32(v->id)==UINT32_MAX||!strcmp((char *)v->reason,"DATABASE_NOT_RECOGNIZED")||!strcmp((char *)v->reason,"IDENTITY_INCOMPLETE"))goto invalid;
  Person p=v->original;
  if(!from_utf8(fields[14],p.b+32)||!from_utf8(fields[15],p.b+84)||!parse_birth(fields[16],&p)||!from_utf8(fields[17],p.b+300)||!from_utf8(fields[18],p.b+196)||!from_utf8(fields[19],p.b+248)||!identity(&p)||!mapping_known(&c,&p))goto invalid;
  unsigned year=u16(p.b+188),snap=u32(p.b+432)/10000;if(snap&&(year>snap||snap-year>100))goto invalid;
  unsigned flags=u32(p.b+444)&CAREER;
  if((flags&CAREER)&&u32(p.b+436)<u16(p.b+188)+5u)goto invalid;
  put32(p.b+444,flags);
  Person *target=c.n?bsearch(&p,c.p,c.n,sizeof *c.p,person_cmp):NULL;
  if(target){
   if(!replace||!(u32(target->b+444)&REVIEW)||memcmp(target->b,v->original.b,32))goto invalid;
   *target=p;
  }else{
   if(!grow(&c,c.n+1))goto done;
   c.p[c.n++]=p;qsort(c.p,c.n,sizeof *c.p,person_cmp);
  }
  v->corrected=p;put32(v->state,1);changed++;
 }
 if(result<0)goto invalid;
 if(!changed){message(report,room,"Nessuna correzione richiesta: compila action con apply, replace_review o skip.");goto done;}
 uint32_t ready;if(!save_catalog(dir,&c,&ready)){message(report,room,"Scrittura fallita: catalogo e database precedenti conservati.");goto done;}
 message(report,room,"CSV importato: %u correzioni, %u giocatori disponibili. Salvataggi invariati.",changed,ready);ok=1;
 if(!export_catalog_csv(dir,&c))message(report,room,"Correzioni salvate. CSV non aggiornato: riprova Esporta CSV.");
 goto done;
invalid:message(report,room,"CSV non valido alla riga %u: chiave/provenienza, azione, data, mapping o duplicato. Nessuna modifica salvata.",line>2?line-1:line);
done:if(f)fclose(f);free(seen);free(keys);catalog_free(&c);import_unlock(held);return ok;
}
int player_import_export_csv(char *report,size_t room)
{
 char dir[1600],lock[1800];Catalog c={0};if(!folder(dir,sizeof dir)||!mkdirs(dir))return 0;
 snprintf(lock,sizeof lock,"%s/import.lock",dir);intptr_t held=import_lock(lock);if(held==-1){message(report,room,"Importazione gia in corso.");return 0;}
 int ok=load_catalog(dir,&c)&&export_catalog_csv(dir,&c);
 message(report,room,ok?"CSV UTF-8 per Excel: %s/correzioni.csv\nCompila action; poi usa Re-importa CSV.":"Impossibile esportare il CSV da %s.",dir);
 catalog_free(&c);import_unlock(held);return ok;
}
int player_import_folder(char *out,size_t room){return folder(out,room);}
void player_import_history(char *out,size_t room)
{
 if(!out||!room)return;
 out[0]=0;char dir[1600];Catalog c={0};
 if(!folder(dir,sizeof dir)||!load_catalog(dir,&c)){message(out,room,"Storico non disponibile.");return;}
 size_t used=0;
 if(c.old_policy)used=(size_t)snprintf(out,room,"Catalogo precedente: riseleziona ZIP per recuperare gli esclusi.\n");
 for(int partial=0;partial<2;partial++){
  if(used<room)used+=(size_t)snprintf(out+used,room-used,"%s\n",partial?"In parte - da correggere":"Importati completamente");
  unsigned shown=0;
  for(uint32_t i=0;i<c.ns;i++){
   unsigned pending=0;for(uint32_t j=0;j<c.ni;j++)if(!memcmp(c.meta[i].digest,c.issues[j].source,32)&&!u32(c.issues[j].state))pending++;
   if((pending!=0)!=partial)continue;
   shown++;
   if(used<room)used+=(size_t)snprintf(out+used,room-used,"%.65s: %u da correggere\n",c.meta[i].filename,pending);
  }
  if(!shown&&used<room)used+=(size_t)snprintf(out+used,room-used,"Nessuno ZIP\n");
 }
 catalog_free(&c);
}
