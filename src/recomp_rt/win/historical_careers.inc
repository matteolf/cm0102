#include "career_corrections.h"

/* Career lookups need the full timeline, including unavailable clubs and
 * gaps. The start screen discards this index before game creation. */
static Map career_choices;
static char (*career_labels)[104];
static uint32_t career_label_count;
typedef struct {uint32_t from,to,club,next;} CareerSpan;
static CareerSpan *career_spans;
static uint32_t career_span_count,career_span_capacity;
static int career_loaded;
static void historical_careers_reset(void)
{
 map_free(&career_choices);free(career_labels);career_labels=NULL;career_label_count=0;
 free(career_spans);career_spans=NULL;career_span_count=career_span_capacity=0;career_loaded=0;
}
static void career_add(const char *key,uint32_t from,uint32_t to,uint32_t club)
{
 if(!*key)return;
 if(career_span_count>=career_choices.mask/2){Map larger={0};if(!map_init(&larger,career_choices.mask+1))rt_fatal("cannot grow career index");for(size_t i=0;i<=career_choices.mask;i++)if(career_choices.rows[i].key&&!map_put(&larger,career_choices.rows[i].key,career_choices.rows[i].value))rt_fatal("cannot grow career identities");map_free(&career_choices);career_choices=larger;}
 if(career_span_count==career_span_capacity){uint32_t n=career_span_capacity?career_span_capacity*2:4096;void *p=realloc(career_spans,(size_t)n*sizeof *career_spans);if(!p)rt_fatal("cannot index career intervals");career_spans=p;career_span_capacity=n;}
 uint32_t head=map_get(&career_choices,key);
 career_spans[career_span_count++]=(CareerSpan){from,to,club,head};
 if(!head){if(!map_put(&career_choices,key,career_span_count))rt_fatal("cannot index career identity");}
 else{size_t i=hash(key)&career_choices.mask;while(strcmp(career_choices.rows[i].key,key))i=(i+1)&career_choices.mask;career_choices.rows[i].value=career_span_count;}
}
static uint32_t career_at(const char *key,unsigned when)
{
 uint32_t result=0;
 for(uint32_t n=map_get(&career_choices,key);n;n=career_spans[n-1].next){CareerSpan *s=career_spans+n-1;if(when<s->from||when>=s->to)continue;if(result&&result!=s->club)return UINT32_MAX;result=s->club;}
 return result?result:(map_get(&career_choices,key)?UINT32_MAX:0);
}
static uint32_t translated_career_destination(const char *name,const char *nation,
                                              uint32_t club_base,uint32_t club_count)
{
 /* Reuse the English aliases from the live intake index. */
 uint32_t club=club_lookup(name,nation);
 if(club==UINT32_MAX)return club;
 if(club<club_base||(club-club_base)%581u||(club-club_base)/581u>=club_count)return 0;
 return (club-club_base)/581u+1u;
}
typedef enum { CAREER_START_SCREEN, CAREER_RAW, CAREER_LIVE } CareerLoad;
enum { CAREER_RECORDED=1, CAREER_ACTIVE=2, CAREER_FUTURE=4 };
static int career_date_valid(unsigned date)
{
 unsigned month=date/100%100,day=date%100;
 return date>=10000000&&date<=99991231&&month>=1&&month<=12&&
        day>=1&&day<=(unsigned)month_days((int)(date/10000),(int)month);
}
static void career_joined_date(uint32_t person,unsigned date)
{
 int year=(int)(date/10000)-game_joined_shift;
 int month=(int)(date/100%100),day=(int)(date%100);
 int last=month_days(year,month);
 date_set(person+62,year,doy(year,month,day>last?last:day));
}
static void historical_careers_load(CareerLoad mode)
{
 int live=mode==CAREER_LIVE,index=mode!=CAREER_START_SCREEN;
 historical_careers_reset();career_loaded=index;
 enum { BASE_CAREERS, TOSCANA_REVIEW };
 static const char *files[]={
  [BASE_CAREERS]="careers.tsv",[TOSCANA_REVIEW]="toscana-verified-careers.tsv",
  "chiesina-careers.tsv","world-cup-2026-careers.tsv","pistoia-careers.tsv","toscana-academy-careers.tsv"
 };
 FILE *inputs[sizeof files/sizeof *files];
 char path[1600];
 unsigned open=0;
 for(unsigned i=0;i<sizeof files/sizeof *files;i++){
  snprintf(path,sizeof path,"%s/HistoricalCareers/%s",win_game_dir,files[i]);
  inputs[i]=host_fopen(path,"rb");
  open+=inputs[i]!=NULL;
 }
 if(!open&&(live||!count))return;
 uint32_t staff=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N),cb=rd32(g_mem,0xae23b4u),nc=rd32(g_mem,0xae235cu),nb=rd32(g_mem,0xae23a8u),nn=rd32(g_mem,0xae2350u);
 uint32_t *chosen=NULL,*joined=NULL;
 uint8_t *observed=NULL;
 Map destinations={0};
 if(!map_init(&destinations,nc*2u))rt_fatal("cannot index career destinations");
 if(index){
  career_labels=calloc(nc?nc:1,sizeof *career_labels);
  if(!career_labels||!map_init(&career_choices,(size_t)count+sn+1024u))rt_fatal("cannot index career timeline");
  career_label_count=nc;
 }
 if(!live){
  chosen=calloc(sn?sn:1,sizeof *chosen);joined=calloc(sn?sn:1,sizeof *joined);
  observed=calloc(sn?sn:1,sizeof *observed);
  if(!chosen||!joined||!observed)rt_fatal("cannot allocate starting career placements");
 }
 char key[416];
 for(uint32_t i=0;i<nc;i++){
  uint32_t c=cb+i*581,ni=rd32(g_mem,c+83);
  if(live){if(ni<nb||(ni-nb)%290)continue;ni=(ni-nb)/290;}
  if(ni>=nn||!string_at(c+4)||!string_at(nb+ni*290+4))continue;
  if(index){
   snprintf(career_labels[i],52,"%.51s",win_str(c+4));
   snprintf(career_labels[i]+52,52,"%.51s",win_str(nb+ni*290+4));
  }
  club_pair_key(key,win_str(c+4),win_str(nb+ni*290+4));if(!map_put(&destinations,key,i+1))rt_fatal("cannot index career club");
  club_key(key,win_str(c+4),win_str(nb+ni*290+4));if(!map_put(&destinations,key,i+1))rt_fatal("cannot index canonical career club");
  if(string_at(c+56)&&*win_str(c+56)){club_pair_key(key,win_str(c+56),win_str(nb+ni*290+4));if(!map_put(&destinations,key,i+1))rt_fatal("cannot index career club alias");}
 }
 StartDate date=historical_starting_date();
 unsigned when=(unsigned)(date.year*10000+date.month*100+date.day),matched=0,moved=0,deferred=0,extended=0;
 char line[1024];
 for(unsigned i=0;i<sizeof files/sizeof *files;i++){
 FILE *f=inputs[i];
 if(!f)continue;
 while(fgets(line,sizeof line,f)){
  if(line[0]=='#')continue;
  char *v[8],*p=line;unsigned n=0;v[n++]=p;
  while(*p){if(*p=='\t'){*p=0;if(n<8)v[n++]=p+1;else{n=0;break;}}if(*p=='\r'||*p=='\n'){*p=0;break;}p++;}
  if(n!=8)continue;
  const char *fields[]={v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7]};
  if(i==BASE_CAREERS&&inputs[TOSCANA_REVIEW]&&career_toscana_reviewed(fields))continue;
  const char *start=career_camarda_legacy_row(fields)?CAMARDA_ACADEMY_START:v[4];
  unsigned from=(unsigned)strtoul(start,NULL,10),to=(unsigned)strtoul(v[5],NULL,10);
  if(to<=from||!career_date_valid(from)||!career_date_valid(to))continue;
  unsigned born=(unsigned)strtoul(v[1],NULL,10),day=(unsigned)strtoul(v[2],NULL,10);
  alias_key(key,v[0],born,day,v[3]);
  char ae[416]="";
  if(gold_ae_nation(v[3]))ae_alias_key(ae,v[0],born,day,v[3]);
  int active=from<=when&&when<to;
  uint32_t id=0;
  if(!live){
   id=map_get(&aliases,key);
   if(!id&&*ae)id=map_get(&aliases,ae);
   if(id==UINT32_MAX||id>sn|| (id&&rd32(g_mem,staff+(id-1)*110+0x61)>=rd32(g_mem,PLAYER_N)))id=0;
   if(id){
    observed[id-1]|=CAREER_RECORDED;
    if(active)observed[id-1]|=CAREER_ACTIVE;
    if(when<from)observed[id-1]|=CAREER_FUTURE;
   }
  }
  if(!index&&(!id||!active))continue;
  char club_identity[416];
  club_pair_key(club_identity,v[6],v[7]);uint32_t club=map_get(&destinations,club_identity);
  char parent[52];if(gold_club_subsidiary_parent(v[6],v[7],parent)){
   club_key(club_identity,parent,v[7]);uint32_t owner=map_get(&destinations,club_identity);
   if(!owner&&live)owner=translated_career_destination(parent,v[7],cb,nc);
   if(owner&&owner!=UINT32_MAX)club=owner;
  }else if(!club){
   club_key(club_identity,v[6],v[7]);club=map_get(&destinations,club_identity);
  }
  if(!club&&live)club=translated_career_destination(v[6],v[7],cb,nc);
  if(!club)club=UINT32_MAX;
  if(index){
   career_add(key,from,to,club);
   if(*ae)career_add(ae,from,to,club);
  }
  if(!id||!active)continue;
  if(club==UINT32_MAX){deferred++;continue;}
  if(chosen[id-1]&&chosen[id-1]!=club)chosen[id-1]=UINT32_MAX;else chosen[id-1]=club;
  if(!joined[id-1]||from<joined[id-1])joined[id-1]=from;
  matched++;
 }
 fclose(f);
 }
 if(!live)for(uint32_t i=0;i<count;i++){
  const uint8_t *record=pack+i*ROW;
  if(!gold_legend_retired_before(record,date.year))continue;
  uint32_t id=alias_present(record);
  if(id&&id!=UINT32_MAX&&id<=sn){
   observed[id-1]=CAREER_RECORDED;
   chosen[id-1]=0;
  }
 }
 /* A gap clears any snapshot affiliation. A completed career also drops
  * its playing record, leaving any separate non-playing role attached. */
 unsigned detached=0,ended=0;
 for(uint32_t i=0;!live&&i<sn;i++){
  unsigned state=observed[i];
  if(!state||(state&CAREER_ACTIVE))continue;
  uint32_t person=staff+i*110;
  int finished=!(state&CAREER_FUTURE),has_other_role=g_mem[person+95]==3;
  if(!finished||!has_other_role){
   detached+=rd32(g_mem,person+57)<nc;
   wr32(g_mem,person+57,UINT32_MAX);
  }
  if(!finished)continue;
  wr32(g_mem,person+0x61,UINT32_MAX);
  g_mem[person+95]=has_other_role?1:6;
  if(!has_other_role){
   wr32(g_mem,person+26,UINT32_MAX);
   g_mem[person+61]=14;
   g_mem[person+0x6d]=0xbd; /* exclude the dormant row from native player search */
  }
  ended++;
 }
 if(!live)for(uint32_t i=0;i<nc;i++){
  uint32_t c=cb+i*581;
  for(unsigned o=215;o<415;o+=4){
   uint32_t id=rd32(g_mem,c+o);
   if(id<sn&&observed[id]&&!(observed[id]&CAREER_ACTIVE))wr32(g_mem,c+o,UINT32_MAX);
  }
 }
 /* Detach all outgoing players first. Full-club swaps must not depend on
  * staff order. This is the raw new-game ID phase, never a saved-world move. */
 for(uint32_t i=0;!live&&i<sn;i++){
  uint32_t target=chosen[i],old=rd32(g_mem,staff+i*110+57);
  if(!target||target==UINT32_MAX||old==target-1||old>=nc)continue;
  for(unsigned o=215;o<415;o+=4)if(rd32(g_mem,cb+old*581+o)==i)wr32(g_mem,cb+old*581+o,UINT32_MAX);
 }
 for(uint32_t i=0;!live&&i<sn;i++){
  uint32_t target=chosen[i];if(!target||target==UINT32_MAX)continue;
  uint32_t s=staff+i*110,old=rd32(g_mem,s+57),cid=target-1;
  if(old==cid){career_joined_date(s,joined[i]);continue;}
  uint32_t c=cb+cid*581,slot=0;
  for(unsigned o=215;o<415;o+=4){if(rd32(g_mem,c+o)==i){slot=c+o;break;}if(!slot&&rd32(g_mem,c+o)==UINT32_MAX)slot=c+o;}
  /* The staff affiliation is authoritative; the native cache holds only
   * 50 IDs. Dynamic rosters recover additional members from staff links. */
  if(!slot)extended++;
  /* Keep the two directions consistent. No saved staff IDs are touched. */
  if(old<nc)for(unsigned o=215;o<415;o+=4)if(rd32(g_mem,cb+old*581+o)==i)wr32(g_mem,cb+old*581+o,UINT32_MAX);
  if(slot)wr32(g_mem,slot,i);wr32(g_mem,s+57,cid);g_mem[s+61]=11;
  career_joined_date(s,joined[i]);moved++;
 }
 map_free(&destinations);free(chosen);free(joined);free(observed);
 fprintf(stderr,"recomp: new-career timeline %04d-%02d-%02d: %u observations matched, %u club moves, %u out-of-period affiliations removed, %u completed careers, %u unavailable/ambiguous destinations deferred, %u members beyond native roster cache; saves unchanged\n",date.year,date.month,date.day,matched,moved,detached,ended,deferred,extended);
}
static void historical_starting_careers(int start_screen)
{
 historical_careers_load(start_screen?CAREER_START_SCREEN:CAREER_RAW);
}
static uint32_t historical_career_club(const uint8_t *r)
{
 if(!career_loaded)historical_careers_load(CAREER_LIVE);
 if(!career_labels)return 0;
 int year=rd16(g_mem,DATE+2),month,day;month_day(year,rd16(g_mem,DATE),&month,&day);
 unsigned when=(unsigned)(year*10000+month*100+day);
 char key[416],full[106];snprintf(full,sizeof full,"%.51s %.51s",r+32,r+84);
 alias_key(key,full,get16(r+188),get16(r+190),(char *)r+300);
 uint32_t choice=career_at(key,when);
 if(!choice&&r[136]){alias_key(key,(char *)r+136,get16(r+188),get16(r+190),(char *)r+300);choice=career_at(key,when);}
 if(!choice&&!get32(r+192)&&gold_ae_nation((char*)r+300)){
  ae_alias_key(key,full,get16(r+188),get16(r+190),(char*)r+300);
  if(*key)choice=career_at(key,when);
 }
 if(!choice||choice==UINT32_MAX||choice>career_label_count)return choice==UINT32_MAX?UINT32_MAX:0;
 uint32_t club=club_lookup(career_labels[choice-1],career_labels[choice-1]+52);return club?club:UINT32_MAX;
}
