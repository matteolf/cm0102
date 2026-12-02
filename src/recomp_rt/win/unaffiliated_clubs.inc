#include "club_aliases.h"
/* File-stage additions only: the native load/id pass builds every runtime
 * reference and save table. No live save's club block is moved or rewritten. */
static uint8_t *extra_club_keep;
static unsigned extra_club_keep_size;
static int extra_club_trimming;
int season_records_unaffiliated(uint32_t id)
{return extra_club_keep && id<extra_club_keep_size && extra_club_keep[id]==2;}
static uint8_t *extra_row(Db *db,int t,int i)
{return i<count(db,t)?row(db,t,i):db->add[t]+(size_t)(i-count(db,t))*rsize(db,t);}

/* Same reference fields as shift_national, including earlier merge additions. */
static void extra_shift_national(Db *db,int first,int nationals,int delta)
{
#define EXTRA_MOVE(p) do{int32_t v=gets32(p);if(v>=first&&v<first+nationals)put32(p,(uint32_t)(v+delta));}while(0)
 for(int t=T_CLUB;t<=T_NAT_CLUB;t++){
  for(int i=0;i<next_id(db,t);i++){uint8_t *r=extra_row(db,t,i);if(t==T_NAT_CLUB)EXTRA_MOVE(r);for(int o=179;o<191;o+=4)EXTRA_MOVE(r+o);}touch(db,t);
 }
 for(int i=0;i<next_id(db,T_STAFF);i++){
  uint8_t *r=extra_row(db,T_STAFF,i);EXTRA_MOVE(r+36);EXTRA_MOVE(r+57);
  if(db->staff_size==STAFF_FILE_SIZE)for(int j=0;j<6;j++)EXTRA_MOVE(r+97+4*j);
 }touch(db,T_STAFF);
 const int tables[]={T_PREFS,T_HISTORY,T_COMP_HISTORY,T_NATION_HISTORY};
 for(unsigned t=0;t<4;t++){
  int id=tables[t];
  for(int i=0;i<next_id(db,id);i++){
   uint8_t *r=extra_row(db,id,i);
   if(id==T_PREFS){for(int j=0;j<6;j++)EXTRA_MOVE(r+4+4*j);}
   else if(id==T_HISTORY)EXTRA_MOVE(r+10);
   else for(int j=0;j<4;j++)EXTRA_MOVE(r+10+4*j);
  }
  if(next_id(db,id))touch(db,id);
 }
#undef EXTRA_MOVE
}
static int extra_clubs_available(void)
{
 char path[1300];snprintf(path,sizeof path,"%s/HistoricalClubs/clubs.tsv",win_game_dir);FILE *f=host_fopen(path,"rb");if(!f)return 0;fclose(f);return 1;
}

static int extra_club_nation(Db *db, const char *name)
{
 for(int i=0;i<next_id(db,T_NATION);i++){
  char country[52];
  field(extra_row(db,T_NATION,i)+4,51,country);
  if(!strcasecmp(country,name))return i;
 }
 /* Historical databases can use another name for the same federation. */
 for(unsigned i=0;i<SEASON_DOMESTIC_CATALOG_COUNT;i++){
  SeasonDomesticCatalog catalog=season_domestic_catalog(i);
  for(size_t j=0;j<catalog.count;j++){
   const SeasonDomesticLeague *league=&catalog.leagues[j];
   if(strcasecmp(name,league->nation))continue;
   int match=-1;
   for(int n=0;n<next_id(db,T_NATION);n++){
    const char *code=(const char *)extra_row(db,T_NATION,n)+83;
    if(strncasecmp(code,league->code,4)&&strncasecmp(code,league->legacy_code,4))continue;
    if(match>=0)return -1;
    match=n;
   }
   return match;
  }
 }
 return -1;
}

static int extra_clubs_add(Db *db)
{
 char path[1300],line[512];snprintf(path,sizeof path,"%s/HistoricalClubs/clubs.tsv",win_game_dir);
 FILE *f=host_fopen(path,"rb");if(!f)return 0;
 if(!fgets(line,sizeof line,f)||strcmp(line,"GOLDEXTRACLUBS1\n")){fclose(f);rt_fatal("invalid extra club registry");}
 unsigned original=(unsigned)next_id(db,T_CLUB),limit=original+2048,added=0,repaired=0,seen=0,skipped=0;
 free(extra_club_keep);extra_club_keep=calloc(limit,1);extra_club_keep_size=limit;if(!extra_club_keep)rt_fatal("extra clubs: out of memory");
 while(fgets(line,sizeof line,f)){
  if(++seen>2048||!strchr(line,'\n'))rt_fatal("extra club registry exceeds limits");
  line[strcspn(line,"\r\n")]=0;char *name=line,*shortname=strchr(name,'\t');if(!shortname)rt_fatal("invalid extra club row");*shortname++=0;
  char *nation=strchr(shortname,'\t');if(!nation)rt_fatal("invalid extra club nation");*nation++=0;
  char *rep=strchr(nation,'\t');if(!rep)rt_fatal("invalid extra club reputation");*rep++=0;
  char *end;long reputation=strtol(rep,&end,10);
  if(*end||reputation<0||reputation>10000||!*name||strlen(name)>50||!*shortname||strlen(shortname)>25||!*nation||strlen(nation)>50)rt_fatal("invalid extra club fields");
  char parent[52];if(gold_club_alias_base(name,parent)){skipped++;continue;} /* Subsidiary teams share the parent record. */
  int ni=extra_club_nation(db,nation);
  if(ni<0){
   if(skipped<8)fprintf(stderr,"recomp: historical club %s skipped: nation %s missing or ambiguous\n",name,nation);
   skipped++;
   continue;
  }
  int id=-1,orphan=-1,template=-1,fresh=0;
  for(unsigned i=0;i<original+added;i++){
   uint8_t *c=extra_row(db,T_CLUB,(int)i);int cn=gets32(c+83);
   if(cn==ni&&template<0)template=(int)i;
   char existing_key[52],requested_key[52];gold_club_parent_key((char*)c+4,existing_key);gold_club_parent_key(name,requested_key);
   int academy_alias=(!strcmp(requested_key,"ponte2000")||!strcmp(requested_key,"chiesinauzzanese"))&&!strcmp(existing_key,requested_key);
   if(!strcmp((char*)c+4,name)||academy_alias){
    if(cn==ni){id=(int)i;break;}
    if(cn<0&&gets32(c+87)<0)orphan=(int)i;
   }
  }
  if(id<0&&orphan>=0){
   id=orphan;uint8_t *c=extra_row(db,T_CLUB,id);put32(c+83,(uint32_t)ni);
   put32(c+87,UINT32_MAX);put32(c+91,UINT32_MAX);put32(c+96,UINT32_MAX);put32(c+475,UINT32_MAX);c[479]=0;touch(db,T_CLUB);repaired++;fresh=1;
  }
  if(id<0){
   if(original+added>=limit)rt_fatal("too many extra clubs");
   uint8_t copy[CLUB_SIZE];memcpy(copy,extra_row(db,T_CLUB,template<0?0:template),sizeof copy);
   uint8_t *c=add_row(db,T_CLUB);memcpy(c,copy,sizeof copy);id=(int)(original+added++);fresh=1;put32(c,(uint32_t)id);
   memset(c+4,0,51);memcpy(c+4,name,strlen(name));memset(c+56,0,26);memcpy(c+56,shortname,strlen(shortname));put32(c+83,(uint32_t)ni);
   put32(c+87,UINT32_MAX);put32(c+91,UINT32_MAX);c[95]=255;put32(c+96,UINT32_MAX);put16(c+128,(int)reputation);
   for(int o=155;o<215;o+=4)put32(c+o,UINT32_MAX);
   for(int o=215;o<475;o+=4)put32(c+o,UINT32_MAX);
   put32(c+475,UINT32_MAX);c[479]=0;
   for(int o=480;o<560;o+=4)put32(c+o,UINT32_MAX);c[580]=0;
  }
  extra_club_keep[id]=fresh?2:1;
 }
 if(ferror(f)){fclose(f);rt_fatal("cannot read extra club registry");}fclose(f);
 if(added)extra_shift_national(db,(int)original,next_id(db,T_NAT_CLUB),(int)added);
 fprintf(stderr,"recomp: historical clubs: %u new without divisions/cups, %u reactivated, %u skipped, %u registry entries; national references shifted before native ID pass\n",added,repaired,skipped,seen);
 return (int)added;
}

