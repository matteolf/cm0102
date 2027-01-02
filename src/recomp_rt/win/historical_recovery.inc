/* Main-idle recovery, never called by the save loader. File reads, validation
 * and indexes are sliced; only one native insertion is allowed per poll.
 * Existing staff/player IDs and their allocations are never replaced. */
static struct {
 FILE *file;
 uint8_t *data;
 size_t read,bytes;
 uint32_t n,crc,expected,validate,cursor,added,existing,failed,young;
 uint32_t index,phase,pass,without_club,reported_seen,resume_cursor;
 int scan_year,scan_day;
 int requested,active,indexed,enabled;
 uint64_t check_at;
 char source[1800],checked[1800];
} recovery;
static void recovery_reset(void)
{
 intake_preference_sort_end();
 if(recovery.file)fclose(recovery.file);
 free(recovery.data);memset(&recovery,0,sizeof recovery);
}
static void recovery_request(void){recovery.requested=1;recovery.enabled=1;}
/* Reported identities get an early diagnostic, without changing matching rules. */
static int recovery_reported_identity(const uint8_t *r)
{
 if(gold_messi_record(r))return 1;
 if(get16(r+188)!=1985||get16(r+190)!=251||get32(r+192)||!gold_ascii_equal((char*)r+32,"Luka")||!gold_ascii_equal((char*)r+300,"Croatia"))return 0;
 char name[208];normalize(name,(char*)r+84);return !strcmp(name,"modric")?2:0;
}
static void recovery_problem(const uint8_t *r,const char *why)
{
 if(recovery.failed++<20||recovery_reported_identity(r))fprintf(stderr,"recomp: missing-player recovery deferred: %.51s %.51s born=%u day=%u identity=%02x%02x%02x%02x: %s; catalogue retained for retry\n",r+32,r+84,get16(r+188),get16(r+190),r[0],r[1],r[2],r[3],why);
}
static int recovery_row_valid(const uint8_t *r,const uint8_t *previous)
{
 unsigned year=get16(r+188),day=get16(r+190);uint8_t any=0;for(int k=0;k<32;k++)any|=r[k];
 if(!any||year<1800||year>9987||day>=(unsigned)(365+leap(year))||get32(r+192)>1||(previous&&memcmp(previous,r,32)>=0))return 0;
 const unsigned offsets[]={32,84,136,196,248,300};
 for(int k=0;k<6;k++)if(!memchr(r+offsets[k],0,51)||((k==1||k==5)&&!r[offsets[k]]))return 0;
 return 1;
}
/* Return 0 while reading, 1 when the immutable pack is ready, -1 on failure.
 * 256 KiB per poll; CRC and row validation finish before anything is exposed. */
static int recovery_pack_step(void)
{
 if(recovery.file){
  size_t n=recovery.bytes-recovery.read;if(n>262144)n=262144;
  if(fread(recovery.data+recovery.read,1,n,recovery.file)!=n)goto bad;
  recovery.crc=crc32_continue(recovery.crc,recovery.data+recovery.read,n);
  recovery.read+=n;
  if(recovery.read<recovery.bytes)return 0;
  if(fgetc(recovery.file)!=EOF||ferror(recovery.file)||~recovery.crc!=recovery.expected)goto bad;
  fclose(recovery.file);recovery.file=NULL;
 }
 if(recovery.data){
  uint32_t stop=recovery.validate+512;if(stop>recovery.n)stop=recovery.n;
  for(;recovery.validate<stop;recovery.validate++){
   uint8_t *r=recovery.data+recovery.validate*ROW;
   if(!recovery_row_valid(r,recovery.validate?r-ROW:NULL))goto bad;
  }
  if(recovery.validate<recovery.n)return 0;
  uint32_t kept=0;
  /* Compact only validated legacy rows; normal current packs take no copy. */
  for(uint32_t i=0;i<recovery.n;i++)if(gold_intake_birth_allowed(recovery.data+i*ROW)){gold_historical_person_fix(recovery.data+i*ROW);if(kept!=i)memcpy(recovery.data+kept*ROW,recovery.data+i*ROW,ROW);kept++;}
  free(pack);pack=recovery.data;recovery.data=NULL;count=kept;attempted=1;append_historical_pack();
  snprintf(pack_source,sizeof pack_source,"%s",recovery.source);++generation;
  fprintf(stderr,"recomp: missing-player recovery: validated %u catalogue players in background slices\n",count);
 }
 return 1;
bad:
 if(recovery.file)fclose(recovery.file);
 recovery.file=NULL;free(recovery.data);recovery.data=NULL;
 fprintf(stderr,"recomp: missing-player recovery: invalid/unreadable pack; career and previous catalogue unchanged: %s\n",recovery.source);
 return -1;
}
/* The same canonical indexes used at creation, populated a small piece at a
 * time. Never use name alone as proof that a person already exists. */
/* Saved name banks cannot be relocated. A unique spelling-equivalent
 * existing row is safe (e.g. accent/uppercase differences); never guess
 * between multiple spellings or write outside the native name allocation. */
static void recovery_name_key(char key[208],const char *name)
{key[0]=1;normalize(key+1,name);}
static uint32_t recovery_name(unsigned table,const char *name)
{
 if(!*name)return 0;
 uint32_t found=map_get(names+table,name);if(found)return found;
 char key[208];recovery_name_key(key,name);
 return key[1]?map_get(names+table,key):0;
}
static void recovery_name_copy(uint8_t *field,uint32_t name)
{
 memset(field,0,52);if(name&&name!=UINT32_MAX)snprintf((char*)field,52,"%.51s",win_str(name));
}
static int recovery_index_step(void)
{
 static const uint32_t bases[]={0xae23f0u,0xae23f4u,0xae23f8u},counts[]={0xae2398u,0xae239cu,0xae23a0u};
 uint32_t ns=rd32(g_mem,STAFF_N),nc=rd32(g_mem,0xae235cu),nn=rd32(g_mem,0xae2350u),staff=rd32(g_mem,STAFF),nat=rd32(g_mem,0xae23a8u),club=rd32(g_mem,0xae23b4u),natclubs=rd32(g_mem,0xae2360u);
 if(!staff||ns<16||ns>2000000u||nc>100000u||nn>2048u||natclubs>nc||(!nat&&nn)||!club)return -1;
 if(!recovery.phase){
  if(!map_init(&present,(size_t)ns+count)||!map_init(&aliases,3u*((size_t)ns+count))||!map_init(&clubs,nc*8u)||!map_init(&nations,(size_t)nn+16u))return -1;
  for(unsigned k=0;k<3;k++)if(rd32(g_mem,counts[k])>1000000u||!map_init(names+k,2u*(size_t)rd32(g_mem,counts[k])+16u))return -1;
  recovery.phase=1;recovery.index=0;
 }
 uint64_t start=host_unix_time_us();unsigned visited=0;
 while(visited++<1024){
  uint32_t i=recovery.index++;char key[416];
  if(recovery.phase<=3){
   unsigned k=recovery.phase-1;uint32_t n=rd32(g_mem,counts[k]),base=rd32(g_mem,bases[k]);
   if(i>=n){recovery.phase++;recovery.index=0;continue;}
   uint32_t p=base+i*60;if(!base||!string_at(p))return -1;
   if(*win_str(p)&&!map_get(names+k,win_str(p))){
    if(!map_put(names+k,win_str(p),p))return -1;
    char spelling[208];recovery_name_key(spelling,win_str(p));
    if(spelling[1]&&!map_put(names+k,spelling,p))return -1;
   }
  }else if(recovery.phase==4){
   if(i>=ns){recovery.phase++;recovery.index=0;continue;}
   uint32_t s=staff+i*110,a=rd32(g_mem,s+4),b=rd32(g_mem,s+8),common=rd32(g_mem,s+12),nation=rd32(g_mem,s+0x1a);
   if((a&&!string_at(a))||!string_at(b)||!*win_str(b))continue;
   pair_key(key,a?win_str(a):"",win_str(b));if(!map_put(&present,key,i+1))return -1;
   if(!nat||nation<nat||(nation-nat)%290u||(nation-nat)/290u>=nn)continue;
   unsigned born=rd16(g_mem,s+18),day=rd16(g_mem,s+16);int m,d;
   if(born<1800||born>9987||day>=365u+(rd32(g_mem,s+20)!=0))continue;
   month_day(rd32(g_mem,s+20)?2000:2001,day,&m,&d);if(d>month_days(born,m))continue;
   char country[32];snprintf(country,sizeof country,"nation%u",rd32(g_mem,nation));
   if(!index_aliases(a?win_str(a):"",win_str(b),string_at(common)?win_str(common):"",born,doy(born,m,d),country,string_at(nation+4)&&gold_ae_nation(win_str(nation+4)),i+1))return -1;
  }else if(recovery.phase==5){
   if(i>=nn){recovery.phase++;recovery.index=0;continue;}
   uint32_t p=nat+i*290;if(!string_at(p+4))return -1;nation_key(key,win_str(p+4));if(*key&&!map_put(&nations,key,p))return -1;
  }else if(recovery.phase==6){
   if(i>=nc-natclubs){recovery.phase++;recovery.index=0;continue;}
   uint32_t c=club+i*581,n=rd32(g_mem,c+83);if(n<nat||!nn||(n-nat)%290||(n-nat)/290>=nn||!string_at(n+4)||!string_at(c+4))continue;
   if(!club_index(win_str(c+4),win_str(n+4),c))return -1;
   if(string_at(c+56)&&*win_str(c+56)){if(!club_index(win_str(c+56),win_str(n+4),c))return -1;}
  }else return english_aliases(club,nc,natclubs,nat,nn)?1:-1;
  if(!(visited%32)&&host_unix_time_us()-start>=1500)return 0;
 }
 return 0;
}
/* Impossible CA is a corrupt live value, not a lower editorial rating.
 * A verified catalogue identity can recover the CA only: preserve PA, every
 * relative skill, personality, contract, IDs and all valid developed values. */
static uint32_t recovery_invalid_ability(uint32_t id)
{
 uint32_t base=rd32(g_mem,PLAYER),n=rd32(g_mem,PLAYER_N),staff=rd32(g_mem,STAFF);
 if(id>=rd32(g_mem,STAFF_N))return 0;
 uint32_t s=staff+id*110u,p=rd32(g_mem,s+0x61);
 if(g_mem[s+0x5f]!=2||rd32(g_mem,s)!=id||p<base||(p-base)%70u||(p-base)/70u>=n||rd32(g_mem,p)!=(p-base)/70u)return 0;
 int ca=(int16_t)rd16(g_mem,p+5);return ca<1||ca>200?p:0;
}
static int recovery_repair_ability(const uint8_t *r,uint32_t id)
{
 uint32_t p=recovery_invalid_ability(id);int ca=(int16_t)get16(r+357);
 if(!p||ca<1||ca>200||alias_present(r)!=id+1)return 0;
 uint32_t s=rd32(g_mem,STAFF)+id*110u,nation=rd32(g_mem,s+0x1a);char key[416];
 nation_key(key,(char*)r+300);
 if(!nation||map_get(&nations,key)!=nation)return 0;
 int before=(int16_t)rd16(g_mem,p+5);wr16(g_mem,p+5,ca);
 fprintf(stderr,"recomp: invalid player ability recovered from verified catalogue identity: staff=%u CA=%d -> %d; remaining live attributes retained\n",id,before,ca);
 return 1;
}
/* Repair only the specifically reported imported identity. An employed player
 * or a player with a recorded club career keeps that employment/history. */
static int recovery_reported_needs_repair(const uint8_t *r,uint32_t id)
{
 uint32_t staff=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N);if(recovery_invalid_ability(id))return 1;if(!gold_messi_record(r)||id>=sn)return 0;
 uint32_t s=staff+id*110,a=rd32(g_mem,s+4),b=rd32(g_mem,s+8),p=rd32(g_mem,s+0x61),players=rd32(g_mem,PLAYER),pn=rd32(g_mem,PLAYER_N);
 if(g_mem[s+0x5f]!=2||rd32(g_mem,s)!=id||!string_at(a)||!string_at(b)||!gold_ascii_equal(win_str(b),"Messi")||(!gold_ascii_equal(win_str(a),"Leo")&&!gold_ascii_equal(win_str(a),"Lionel"))||p<players||(p-players)%70u||(p-players)/70u>=pn)return 0;
 if(strcmp(win_str(a),"Lionel"))return 1;
 uint32_t common=rd32(g_mem,s+12);if(string_at(common)&&gold_ascii_equal(win_str(common),"Leo Messi"))return 1;
 uint32_t manager=rd32(g_mem,0xb74350u),pid=(p-players)/70u,table=manager?rd32(g_mem,manager+0x30):0;
 return !free_agent(r)&&!rd32(g_mem,s+0x39)&&table&&pid<rd32(g_mem,manager+0x34)&&rd32(g_mem,table+pid*39u+20)==UINT32_MAX;
}
static int recovery_repair_reported(const uint8_t *r,uint32_t id,int year,int today)
{
 int repaired=recovery_repair_ability(r,id);
 if(!gold_messi_record(r)||!recovery_reported_needs_repair(r,id))return repaired;
 uint32_t s=rd32(g_mem,STAFF)+id*110u,p=rd32(g_mem,s+0x61),pn=rd32(g_mem,PLAYER_N),sn=rd32(g_mem,STAFF_N);char key[416];
 nation_key(key,(char*)r+300);uint32_t nation=map_get(&nations,key);
 unsigned born=rd16(g_mem,s+18),day=rd16(g_mem,s+16);int m,d;
 if(born!=1987||day>=365u+(rd32(g_mem,s+20)!=0)||!nation||nation==UINT32_MAX||rd32(g_mem,s+0x1a)!=nation)return repaired;
 month_day(rd32(g_mem,s+20)?2000:2001,day,&m,&d);if(m!=6||d!=24)return repaired;
 uint32_t first=map_get(names,"Lionel");if(!first||first==UINT32_MAX){recovery_problem(r,"Lionel canonical name unavailable; existing identity preserved");return repaired;}
 repaired=1;wr32(g_mem,s+4,first);uint32_t common=map_get(names+2,"Lionel Messi");wr32(g_mem,s+12,common==UINT32_MAX?0:common);
 uint32_t manager=rd32(g_mem,0xb74350u),pid=rd32(g_mem,p),table=manager?rd32(g_mem,manager+0x30):0;
 if(free_agent(r)||rd32(g_mem,s+0x39)||!table||pid>=rd32(g_mem,manager+0x34)||rd32(g_mem,table+pid*39u+20)!=UINT32_MAX)return repaired;
 uint32_t club=initial_club(r);if(!club||club==UINT32_MAX){recovery_problem(r,"reported source club still unavailable; no arbitrary placement");return repaired;}
 uint32_t contract=call(0x4cf5a0u,rd32(g_mem,CONTRACTS),1,&s);if(rt_unwinding||contract)return repaired;
 if(!club_teams_reserve(1)||!contracts_reserve(1)){recovery_problem(r,"contract capacity unavailable for reported initial placement");return repaired;}
 uint8_t *live=preserve_live_players(pn,sn);uint32_t args[]={s,club};uint32_t result=call(0x7a6f10u,rd32(g_mem,REGEN),2,args);
 if(rt_unwinding){free(live);return repaired;}
 restore_live_players(live,pn,sn);contract=call(0x4cf5a0u,rd32(g_mem,CONTRACTS),1,&s);if(rt_unwinding)return repaired;
 if(!(result&255u)||rd32(g_mem,s+0x39)!=club||!contract||rd32(g_mem,contract)!=id){recovery_problem(r,"native reported-player club placement incomplete; player retained");return 1;}
 int cm,cd;month_day(year,today,&cm,&cd);if(cd>month_days(year+2,cm))cd=month_days(year+2,cm);
 date_set(contract+0x25,year,today);date_set(contract+0x2d,year+2,doy(year+2,cm,cd));memcpy(g_mem+s+0x46,g_mem+contract+0x2d,8);g_mem[contract+0x35]=(uint8_t)((g_mem[contract+0x35]&0xc0u)|2u);
 stats_club_record(p);if(rt_unwinding)return 1;
 int age=(int16_t)rd16(g_mem,s+0x18);unsigned team=youth_team_for_club(club,age);if(team==CLUB_RESERVES&&!call(0x542740u,0,1,&club))team=CLUB_FIRST;if(rt_unwinding)return 1;
 if(!club_team_move(rd32(g_mem,club),id,team,age))recovery_problem(r,"native initial contract restored; squad assignment needs review");
 fprintf(stderr,"recomp: corrected reported import: Lionel Messi staff=%u club=%.50s; IDs, attributes and prior careers preserved\n",id,win_str(club+4));return 1;
}
static void recovery_poll_inner(void)
{
 if(!recovery.enabled)return;
 const char *off=getenv("RECOMP_HISTORICAL_INTAKE");if(off&&!strcmp(off,"off"))return;
 uint64_t now=host_unix_time_us();
 if(!recovery.active){
  if(!recovery.requested&&now<recovery.check_at)return;
  recovery.check_at=now+2000000;
  const char *override=getenv("RECOMP_INTAKE_PACK"),*source=override&&*override?override:player_import_pack_path();
  if(!source||!*source){recovery.requested=0;return;}
  int changed=strcmp(recovery.checked,source)!=0;
  if(!changed&&!recovery.requested)return;
  snprintf(recovery.checked,sizeof recovery.checked,"%s",source);
  snprintf(recovery.source,sizeof recovery.source,"%s",source);
  recovery.requested=0;recovery.cursor=recovery.added=recovery.existing=recovery.failed=recovery.young=0;
  recovery.phase=recovery.index=recovery.pass=recovery.without_club=recovery.reported_seen=recovery.resume_cursor=0;recovery.scan_year=0;recovery.indexed=0;staff_cursor=0;
  if(!pack||strcmp(pack_source,source)){
   FILE *f=host_fopen(source,"rb");uint8_t h[24];
   if(!f){fprintf(stderr,"recomp: missing-player recovery: cannot open %s; saved career unchanged\n",source);return;}
   if(fread(h,1,24,f)!=24||memcmp(h,"BOSINPK1",8)||get32(h+8)!=1||get32(h+16)!=ROW||get32(h+12)>LIMIT){fclose(f);fprintf(stderr,"recomp: missing-player recovery: invalid pack header %s; saved career unchanged\n",source);return;}
   recovery.n=get32(h+12);recovery.bytes=(size_t)recovery.n*ROW;
   recovery.data=malloc(recovery.bytes?recovery.bytes:1);if(!recovery.data){fclose(f);return;}
   recovery.file=f;recovery.read=0;recovery.validate=0;recovery.crc=~0u;recovery.expected=get32(h+20);
  }
  recovery.active=1;return;
 }
 int ready=recovery_pack_step();if(ready<=0){if(ready<0)recovery.active=0;return;}
 int year=rd16(g_mem,DATE+2),today=(int16_t)rd16(g_mem,DATE);
 if(year<1900||year>9987||today<0||today>=365+leap(year))return;
 /* A large older backlog can span several in-game dates. Do not make a
  * newly eligible birthday wait behind it. Preserve its cursor, refresh
  * live identity indexes after simulation, and service the new date first. */
 if(recovery.scan_year&&(recovery.scan_year!=year||recovery.scan_day!=today)){
  if(recovery.pass==2)recovery.resume_cursor=recovery.cursor;
  recovery.pass=recovery.cursor=recovery.reported_seen=0;
  recovery.phase=recovery.index=0;recovery.indexed=0;staff_cursor=0;
  intake_preference_sort_end();
  recovery.requested=0;
  fprintf(stderr,"recomp: missing-player recovery: new date %d/%d; birthday priority restarted, older backlog resumes at %u\n",year,today+1,recovery.resume_cursor);
 }
 recovery.scan_year=year;recovery.scan_day=today;
 if(recovery.phase&&!recovery.indexed){
  int result=recovery_index_step();if(result<0){fprintf(stderr,"recomp: missing-player recovery: canonical indexes unavailable; no existing person replaced\n");recovery.active=0;}else{recovery.indexed=result;if(result)intake_preference_sort_begin(rd32(g_mem,0xb74350u),rd32(g_mem,STAFF_N));}
  return;
 }
 uint64_t start=host_unix_time_us();unsigned visited=0;
 while(recovery.cursor<count&&visited++<8192&&!rt_unwinding){
  const uint8_t *r=pack+recovery.cursor*ROW;uint32_t id;
  int bd,age=born_age(r,year,today,&bd);
  /* First check reported people, then every newly eligible 12-year-old,
   * then the older backlog. A full catalogue scan is never a birthday gate.
   * Keep the active scan on date changes; the next requested pass catches
   * anyone turning 12 after their row was visited. */
  int reported=recovery_reported_identity(r);
  if(recovery.pass==0&&!reported)goto next;
  if(reported)recovery.reported_seen|=(unsigned)reported;
  if(recovery.pass==1&&(reported||age!=12))goto next;
  if(recovery.pass==2&&(reported||age==12))goto next;
  /* A saved identity may have retired. Never resurrect/reassign its ID. */
  if(intake_ledger_find(r,&id)){
   if(recovery_reported_needs_repair(r,id)){
    if(!recovery.indexed){int result=recovery_index_step();if(result<0){recovery.active=0;return;}recovery.indexed=result;return;}
    if(recovery_repair_reported(r,id,year,today)){recovery.existing++;recovery.cursor++;return;}
   }
   recovery.existing++;goto next;
  }
  if(gold_legend_retired_before(r,year))goto next;
  if(age<12){recovery.young++;goto next;}
  if(!recovery.indexed){recovery.phase=0;int result=recovery_index_step();if(result<0){recovery.active=0;return;}recovery.indexed=result;if(result)intake_preference_sort_begin(rd32(g_mem,0xb74350u),rd32(g_mem,STAFF_N));return;}
  char same_name[416];pair_key(same_name,(char*)r+32,(char*)r+84);
  if(get32(r+192)&&map_get(&present,same_name)){recovery_problem(r,"estimated birthday cannot safely distinguish existing namesake");goto next;}
  uint32_t existing=alias_present(r);
  /* Full-name aliases deliberately ignore very short strings. Exact canonical
   * first/surname + complete birth + nationality also protects short nicknames. */
  if(!existing&&!get32(r+192)){
   uint32_t candidate=map_get(&present,same_name);
   if(candidate&&candidate!=UINT32_MAX){
    uint32_t person=rd32(g_mem,STAFF)+(candidate-1)*110u;unsigned born=rd16(g_mem,person+18),day=rd16(g_mem,person+16);int m,d;
    char country[416];nation_key(country,(char*)r+300);uint32_t nation=map_get(&nations,country);
    if(born==get16(r+188)&&day<365u+(rd32(g_mem,person+20)!=0)&&nation&&nation!=UINT32_MAX&&rd32(g_mem,person+0x1a)==nation){
     month_day(rd32(g_mem,person+20)?2000:2001,day,&m,&d);
     if(d<=month_days(born,m)&&doy(born,m,d)==(int)get16(r+190))existing=candidate;
    }
   }else if(candidate==UINT32_MAX&&strlen(same_name)<7)existing=UINT32_MAX;
  }
  if(existing){
   if(existing==UINT32_MAX)recovery_problem(r,"ambiguous birth/name/nationality match");
   else{if(!intake_ledger_record(r,existing-1)){recovery_problem(r,"identity ledger full");goto next;}recovery.existing++;if(recovery_repair_reported(r,existing-1,year,today)){recovery.cursor++;return;}}
   goto next;
  }
  char key[416];nation_key(key,(char*)r+300);uint32_t nation=map_get(&nations,key);
  if(!nation||nation==UINT32_MAX){recovery_problem(r,"nationality unavailable/ambiguous in this career");goto next;}
  uint32_t first=recovery_name(0,(char*)r+32),last=recovery_name(1,(char*)r+84);
  if(!first&&gold_messi_record(r))first=recovery_name(0,"Leo");
  if((r[32]&&(!first||first==UINT32_MAX))||!last||last==UINT32_MAX){recovery_problem(r,"canonical name missing in saved database");goto next;}
  uint32_t pn=rd32(g_mem,PLAYER_N),sn=rd32(g_mem,STAFF_N),players=rd32(g_mem,PLAYER);
  if(!players||pn>=rt_block_size(players)/70u||!intake_ledger_reserve(1)||!club_teams_reserve(1)||!contracts_reserve(1)){recovery_problem(r,"reserved capacity unavailable; live tables kept in place");goto next;}
  uint32_t club=initial_club(r);
  /* An unavailable or ambiguous historical employer must not prevent a
   * verified player from entering the saved career. Keep them searchable
   * as a free agent, without inventing employment or changing the catalogue. */
  int unresolved=club==UINT32_MAX||(!free_agent(r)&&!club);
  if(unresolved)club=0;
  uint8_t seed[ROW];memcpy(seed,r,ROW);
  if(!club){memset(seed+196,0,104);seed[430]='F';seed[431]='A';}
  recovery_name_copy(seed+32,first);recovery_name_copy(seed+84,last);
  recovery_name_copy(seed+136,recovery_name(2,(char*)r+136)); /* optional display alias */
  uint8_t *live=preserve_live_players(pn,sn);
  int inserted=insert_player(seed,club,nation,age,bd);
  if(rt_unwinding){free(live);recovery.active=0;return;}
  restore_live_players(live,pn,sn);
  if(inserted){
   intake_ledger_seal();recovery.added++;
   if(unresolved){recovery.without_club++;if(recovery.without_club<=20||reported)fprintf(stderr,"recomp: missing-player recovery: %.51s %.51s available as free agent; unresolved historical club %.51s; source retained\n",r+32,r+84,r+196);}
   pair_key(same_name,(char*)r+32,(char*)r+84);if(intake_ledger_find(r,&id)&&!map_put(&present,same_name,id+1))recovery.indexed=0;
   char country[32];snprintf(country,sizeof country,"nation%u",rd32(g_mem,nation));
   if(intake_ledger_find(r,&id)&&!get32(r+192)&&!index_aliases((char*)r+32,(char*)r+84,(char*)r+136,get16(r+188),get16(r+190),country,gold_ae_nation((char*)r+300),id+1))recovery.indexed=0;
   fprintf(stderr,"recomp: missing-player recovered: %.51s %.51s age=%d staff=%u; existing career preserved\n",r+32,r+84,age,id);
  }else recovery_problem(r,"no unused staff/name slot or native placement could not complete");
  recovery.cursor++;return; /* one native lifecycle per main idle poll */
next:
  recovery.cursor++;
  if(!(visited%64)&&host_unix_time_us()-start>=1500)return;
 }
 if(recovery.cursor>=count){
  if(recovery.pass<2){
   if(!recovery.pass&&recovery.reported_seen!=3)fprintf(stderr,"recomp: reported identities in validated catalogue: Lionel Messi=%s; Luka Modric=%s (missing from catalogue cannot be recovered from a save alone)\n",(recovery.reported_seen&1)?"yes":"no",(recovery.reported_seen&2)?"yes":"no");
   recovery.pass++;recovery.cursor=recovery.pass==2?recovery.resume_cursor:0;return;
  }
  fprintf(stderr,"recomp: missing-player recovery complete: checked=%u added=%u existing=%u under12=%u deferred=%u recovered_without_club=%u; missing players checked against recorded career end dates\n",count,recovery.added,recovery.existing,recovery.young,recovery.failed,recovery.without_club);
  intake_preference_sort_end();recovery.active=0;
 }
}

static void recovery_poll(void)
{
 static int busy;if(busy)return;busy=1;recovery_poll_inner();busy=0;
}
