#include "club_aliases.h"
#include "club_foundings.h"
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
 int translated=-1;
 for(int i=0;i<next_id(db,T_NATION);i++){
  char country[52];field(extra_row(db,T_NATION,i)+4,51,country);
  if(!strcasecmp(gold_club_federation(country),gold_club_federation(name))){
   if(translated>=0)return -1;
   translated=i;
  }
 }
 if(translated>=0)return translated;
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

/* Verified Italian club identities. Stadium and city records are shared only
 * when both the place and the nation match. Zero represents unknown capacity. */
static int verified_club_city(Db *db, int nation, const char *name)
{
 for(int i=0;i<next_id(db,T_CITY);i++){
  uint8_t *city=extra_row(db,T_CITY,i);
  char existing[27];field(city+4,26,existing);
  if(gets32(city+0x1f)==nation&&!strcasecmp(existing,name))return i;
 }
 int id=next_id(db,T_CITY);
 uint8_t *city=add_row(db,T_CITY);
 put32(city,(uint32_t)id);
 memcpy(city+4,name,strlen(name));
 put32(city+0x1f,(uint32_t)nation);
 return id;
}

static int verified_club_ground(Db *db, int city, const char *name)
{
 for(int i=0;i<next_id(db,T_STADIUM);i++){
  uint8_t *ground=extra_row(db,T_STADIUM,i);
  char existing[52];field(ground+4,51,existing);
  if(gets32(ground+0x38)==city&&!strcasecmp(existing,name))return i;
 }
 int id=next_id(db,T_STADIUM);
 uint8_t *ground=add_row(db,T_STADIUM);
 put32(ground,(uint32_t)id);
 memcpy(ground+4,name,strlen(name));
 put32(ground+0x38,(uint32_t)city);
 put32(ground+0x48,UINT32_MAX);
 return id;
}

static void verified_club_identity(Db *db, int id, int nation, const char *key)
{
 const VerifiedClub *data=verified_club_by_key(key);
 if(!data)return;
 int ponte=data==verified_clubs+VERIFIED_PONTE;
 uint8_t *club=extra_row(db,T_CLUB,id);
 club[0x64]=3; /* Native amateur status. Ponte carries the Gold youth-only classification. */
 int city=verified_club_city(db,nation,data->city);
 int ground=verified_club_ground(db,city,data->ground);
 int secondary=data->secondary_ground?verified_club_ground(db,city,data->secondary_ground):-1;
 put32(club+0x69,(uint32_t)ground);
 put32(club+0x6e,(uint32_t)secondary);
 int white=colour_id(db,"White");
 int home=colour_id(db,ponte?"Red":"Maroon");
 int away=ponte?colour_id(db,"Blue"):white;
 int colours[]={white,home,ponte?white:home,away,-1,-1};
 for(unsigned i=0;i<6;i++)put32(club+0x83+4*i,(uint32_t)colours[i]);
 touch(db,T_CLUB);
}

typedef struct {
 const char *name,*nation,*city,*stadium;
} ResearchedClubGround;
static const ResearchedClubGround researched_grounds[]={
#include "../../../packaging/club-organizations/researched-club-grounds.inc"
#include "../../../packaging/pistoia/club-grounds.inc"
};

static void researched_club_ground(Db *db,int id,int nation,const char *name)
{
 const char *code=(char*)extra_row(db,T_NATION,nation)+83;
 for(size_t i=0;i<sizeof researched_grounds/sizeof *researched_grounds;i++){
  const ResearchedClubGround *data=researched_grounds+i;
  if(strcmp(data->name,name)||strncmp(code,data->nation,3))continue;
  int city=verified_club_city(db,nation,data->city);
  int ground=verified_club_ground(db,city,data->stadium);
  uint8_t *club=extra_row(db,T_CLUB,id);
  put32(club+0x69,(uint32_t)ground);
  put32(club+0x6e,UINT32_MAX);
  touch(db,T_CLUB);
  return;
 }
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
  char parent[52];if(gold_club_subsidiary_parent(name,nation,parent)){skipped++;continue;} /* Subsidiary teams share the parent record. */
  int ni=extra_club_nation(db,nation);
  if(ni<0){
   if(skipped<8)fprintf(stderr,"recomp: historical club %s skipped: nation %s missing or ambiguous\n",name,nation);
   skipped++;
   continue;
  }
  char requested_key[52];gold_club_parent_key(name,requested_key);
  int verified=(!strcasecmp(nation,"Italy")||!strcasecmp(nation,"Italia"))&&verified_club_by_key(requested_key);
  int id=-1,orphan=-1,template=-1,fresh=0,variant=-1,variants=0;
  char identity[52];gold_club_national_identity_key(name,nation,identity);
  for(unsigned i=0;i<original+added;i++){
   uint8_t *c=extra_row(db,T_CLUB,(int)i);int cn=gets32(c+83);
   if(cn==ni&&template<0)template=(int)i;
   int academy_alias=0;
   if(verified){
    char existing_key[52];gold_club_parent_key((char*)c+4,existing_key);
    academy_alias=!strcmp(existing_key,requested_key);
   }
   if(!strcmp((char*)c+4,name)||academy_alias){
    if(cn==ni){id=(int)i;break;}
    if(cn<0&&gets32(c+87)<0)orphan=(int)i;
   }
   if(cn==ni){
    char have[52];gold_club_national_identity_key((char*)c+4,nation,have);
    if(*identity&&!strcmp(identity,have)){variant=(int)i;variants++;}
   }
  }
  if(id<0&&variants==1)id=variant;
  if(id<0&&variants>1){
   fprintf(stderr,"recomp: historical club %s already has %d ambiguous spelling matches in %s; no duplicate added\n",name,variants,nation);
   skipped++;continue;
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
   gold_club_title_case(c+4,51);gold_club_title_case(c+56,26);
   put32(c+87,UINT32_MAX);put32(c+91,UINT32_MAX);c[95]=255;put32(c+96,UINT32_MAX);put16(c+128,(int)reputation);
   for(int o=155;o<215;o+=4)put32(c+o,UINT32_MAX);
   for(int o=215;o<475;o+=4)put32(c+o,UINT32_MAX);
   put32(c+475,UINT32_MAX);c[479]=0;
   for(int o=480;o<560;o+=4)put32(c+o,UINT32_MAX);c[580]=0;
  }
  if(verified)verified_club_identity(db,id,ni,requested_key);
  else if(fresh)researched_club_ground(db,id,ni,name);
  if(fresh)extra_club_keep[id]=2;else if(!extra_club_keep[id])extra_club_keep[id]=1;
 }
 if(ferror(f)){fclose(f);rt_fatal("cannot read extra club registry");}fclose(f);
 if(added)extra_shift_national(db,(int)original,next_id(db,T_NAT_CLUB),(int)added);
 fprintf(stderr,"recomp: historical clubs: %u new without divisions/cups, %u reactivated, %u skipped, %u registry entries; national references shifted before native ID pass\n",added,repaired,skipped,seen);
 return (int)added;
}

/* Keep future clubs in their native slots through the trim, without a
 * nation, divisions or personnel. They are affiliated at their founding. */
static void clubs_reserve_future(Db *db, int year)
{
 StartDate start;
 unsigned start_date=(unsigned)year*10000u+101u;
 if(start_date_read(year,&start))start_date=(unsigned)(start.year*10000+start.month*100+start.day);
 unsigned clubs=(unsigned)next_id(db,T_CLUB);
 int nations=next_id(db,T_NATION),reserved=0;
 uint8_t *future=calloc(clubs?clubs:1,1);
 if(!future)rt_fatal("cannot reserve future clubs");
 for(unsigned i=0;i<clubs;i++){
  uint8_t *club=extra_row(db,T_CLUB,(int)i);
  int nation=gets32(club+0x53);
  if(nation<0||nation>=nations)continue;
  char name[52];field(club+4,51,name);
  const char *code=(char*)extra_row(db,T_NATION,nation)+83;
  ClubFounding found=club_founding(name,code);
  unsigned closed=club_dissolution_boundary(found.end);
  int dissolved=closed&&closed<=start_date&&gets32(club+0x57)<0&&gets32(club+0x60)<0;
  if((!found.date||found.date<start_date)&&!dissolved)continue;
  ClubFounding unqualified=club_founding(name,NULL);
  if(!unqualified.date||strncmp(unqualified.nation_code,found.nation_code,3)){
   /* A name shared by countries can be restored via its home city's nation. */
   int ground=gets32(club+0x69);
   if(ground<0||ground>=next_id(db,T_STADIUM))continue;
   int city=gets32(extra_row(db,T_STADIUM,ground)+0x38);
   if(city<0||city>=next_id(db,T_CITY)||gets32(extra_row(db,T_CITY,city)+0x1f)!=nation)continue;
  }
  if(!extra_club_keep){
   extra_club_keep=calloc(clubs,1);
   extra_club_keep_size=clubs;
   if(!extra_club_keep)rt_fatal("cannot retain future clubs");
  }
  future[i]=1;
  reserved++;
  put32(club+0x53,UINT32_MAX);
  put32(club+0x57,UINT32_MAX);
  put32(club+0x5b,UINT32_MAX);
  put32(club+0x60,UINT32_MAX);
  club[CLUB_LAST_POSITION]=dissolved?CLUB_DISSOLVED:CLUB_FOUNDING_PENDING;
  club[0x244]=0;
  for(int offset=0x9b;offset<=0xd3;offset+=4)put32(club+offset,UINT32_MAX);
  for(int offset=0xd7;offset<0x1db;offset+=4)put32(club+offset,UINT32_MAX);
  for(int offset=0x1e0;offset<0x230;offset+=4)put32(club+offset,UINT32_MAX);
  extra_club_keep[i]=2;
 }
 if(reserved){
  touch(db,T_CLUB);
  for(int j=0;j<next_id(db,T_STAFF);j++){
   uint8_t *staff=extra_row(db,T_STAFF,j);
   uint32_t club=get32(staff+57);
   if(club>=clubs||!future[club])continue;
   put32(staff+57,UINT32_MAX);
   staff[61]=14;
   touch(db,T_STAFF);
  }
  fprintf(stderr,"recomp: %d clubs held outside the active database by founding or dissolution dates\n",reserved);
 }
 free(future);
}
