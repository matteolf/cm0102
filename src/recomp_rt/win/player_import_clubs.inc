/* Merge a shipped registry into the installed one, keyed by name and nation. */
typedef struct {
 char line[512];
 char name[51], nation[51];
} HistoricalClubEntry;

/* The installed registry may predate the corrected shipped catalogue.
 * Only explicitly verified same-nation spelling variants are renamed here:
 * arbitrary similar club names and the first local reputation are preserved. */
static void canonical_historical_club(char name[51],char short_name[26],char nation[51])
{
 const char *translated=gold_club_translation(name,nation);
 if(translated){
  const char *federation=gold_club_federation(nation);
  if(federation!=nation)strcpy(nation,federation);
  /* Registry entries retain the first local reputation, but only one name. */
  if(!strcasecmp(name,short_name)||gold_club_translation(short_name,nation))
   snprintf(short_name,26,"%.25s",translated);
  strcpy(name,translated);
  return;
 }
 static const struct { const char *nation,*name; } verified[]={
  {"Belgium","Royal Antwerp F.C."},
  {"Belgium","Royal Standard Club Li\350ge"},
  {"Spain","R.C.D. Espanyol"}
 };
 char identity[52];gold_club_identity_key(name,identity);
 for(size_t i=0;i<sizeof verified/sizeof *verified;i++){
  char canonical[52];gold_club_identity_key(verified[i].name,canonical);
  if(strcasecmp(nation,verified[i].nation)||strcmp(identity,canonical))continue;
  if(!strcasecmp(name,short_name))snprintf(short_name,26,"%.25s",verified[i].name);
  strcpy(name,verified[i].name);
  return;
 }
}

static int read_historical_clubs(FILE *file,HistoricalClubEntry *entries,size_t *count)
{
 char line[512];
 if(!fgets(line,sizeof line,file)||strcspn(line,"\r\n")!=strlen("GOLDEXTRACLUBS1")||
    strncmp(line,"GOLDEXTRACLUBS1",strlen("GOLDEXTRACLUBS1")))return 0;
 while(fgets(line,sizeof line,file)){
  char name[51],short_name[26],nation[51],trailing;
  unsigned reputation;
  if(!strchr(line,'\n')||
     sscanf(line,"%50[^\t]\t%25[^\t]\t%50[^\t]\t%u %c",name,short_name,nation,&reputation,&trailing)!=4||
     reputation>10000)return 0;
  canonical_historical_club(name,short_name,nation);
  char parent[52];if(gold_club_subsidiary_parent(name,nation,parent))continue;
  size_t index=0;
  while(index<*count&&(strcasecmp(entries[index].name,name)||strcasecmp(entries[index].nation,nation)))index++;
  if(index<*count)continue;
  if(*count>=2048)return 0;
  HistoricalClubEntry *entry=entries+(*count)++;
  strcpy(entry->name,name);
  strcpy(entry->nation,nation);
  snprintf(entry->line,sizeof entry->line,"%s\t%s\t%s\t%u\n",name,short_name,nation,reputation);
 }
 return !ferror(file);
}

int player_import_merge_historical_clubs(const char *incoming,const char *installed)
{
 char temporary[2000], lock_path[2000];
 int length=snprintf(temporary,sizeof temporary,"%s.installing",installed);
 if(length<0||(size_t)length>=sizeof temporary)return 0;
 length=snprintf(lock_path,sizeof lock_path,"%s.lock",installed);
 if(length<0||(size_t)length>=sizeof lock_path)return 0;
 intptr_t held=import_lock(lock_path);
 if(held==-1)return 0;
 HistoricalClubEntry *entries=calloc(2048,sizeof *entries);
 if(!entries){import_unlock(held);return 0;}
 size_t count=0;
 FILE *local=host_fopen(installed,"rb");
 int ok=local?read_historical_clubs(local,entries,&count):errno==ENOENT;
 if(local)fclose(local);
 FILE *source=ok?host_fopen(incoming,"rb"):NULL;
 ok=source&&read_historical_clubs(source,entries,&count);
 if(source)fclose(source);
 FILE *out=ok?host_fopen(temporary,"wb"):NULL;
 if(out){
  ok=fputs("GOLDEXTRACLUBS1\n",out)!=EOF;
  for(size_t i=0;ok&&i<count;i++)ok=fputs(entries[i].line,out)!=EOF;
  if(ok)ok=fflush(out)==0&&host_sync(out)==0;
  if(fclose(out))ok=0;
  if(ok)ok=host_replace(temporary,installed)==0;
  if(!ok)host_unlink(temporary);
 }else ok=0;
 free(entries);
 import_unlock(held);
 return ok;
}
