/* Host-file overlay before the native ID pass. No save or installed source is
 * rewritten. Removed temporal actors occupy neutral, non-playing reserve rows;
 * every remaining source reference keeps its original remapped ID. */
static int historical_world_overlay(const char *dir,int year)
{
 char marker[1300];snprintf(marker,sizeof marker,"%s/gold-historical-world.txt",dir);
 FILE *f=host_fopen(marker,"rb");if(!f)return 0;
 char magic[16]={0};int valid=fread(magic,1,10,f)==10&&!memcmp(magic,"GOLDHIST1\n",10);fclose(f);
 if(!valid)rt_fatal("invalid historical world marker");
 char log[300];if(!db_read(&merged,dir,log,sizeof log))rt_fatal("historical world: %s",log);
 loaded_file_clubs=count(&merged,T_CLUB);loaded_records=extra_clubs_add(&merged);
 clubs_reserve_future(&merged,year);
 if(season_code_on()){
  loaded_records+=italian_pyramid_records(&merged,year);
  loaded_records+=ita_second_team_records(&merged,year);
 }
 loaded_season=year;loaded_staff_rows=(uint32_t)count(&merged,T_STAFF);
 if(merged.staff_size!=STAFF_FILE_SIZE)rt_fatal("historical world requires canonical staff format");
 unsigned n=(unsigned)count(&merged,T_STAFF);uint8_t *inactive=calloc(n?n:1,1);if(!inactive)rt_fatal("historical world: out of memory");
 size_t end_size=0;char found[256];uint8_t *ends=read_all(dir,"gold-careers.bin",&end_size,found,sizeof found);
 if(!ends||end_size!=8u+8u*n||memcmp(ends,"GHTM0002",8))rt_fatal("historical world: missing or invalid career metadata");
 StartDate selected={year,1,1};start_date_read(year,&selected);
 unsigned hidden=0,retired=0;
 for(unsigned i=0;i<n;i++){
  uint8_t *s=row(&merged,T_STAFF,(int)i);int born=get16(s+18),day=get16(s+16),has_player=gets32(s+145)>=0;
  int age;unsigned metadata=get32(ends+8+8u*i),end=metadata&65535u;int future_np=(metadata&65536u)!=0;unsigned np_from=get32(ends+12+8u*i);
  char identity[3][64]={{0}},country[64]="";
  for(unsigned k=0;k<3;k++){int id=gets32(s+4+k*4);if(id>=0&&id<count(&merged,T_FIRST+k))field(row(&merged,T_FIRST+k,id),51,identity[k]);}
  int ni=gets32(s+26);if(ni>=0&&ni<count(&merged,T_NATION))field(row(&merged,T_NATION,ni)+4,51,country);
  int birth_day=day,actual_leap=born%4==0&&(born%100!=0||born%400==0),source_leap=get32(s+20)!=0;
  if(day>=59)birth_day+=actual_leap-source_leap;
  static const int months[]={31,28,31,30,31,30,31,31,30,31,30,31};
  int bm=1,bd=birth_day;
  while(bm<12){int days=months[bm-1]+(bm==2&&actual_leap);if(bd<days)break;bd-=days;bm++;}bd++;
  if(bm==2&&bd==29&&!is_leap(year))bd=28;
  age=year-born-(selected.month<bm||(selected.month==bm&&selected.day<bd));
  unsigned known=gold_career_end(identity[0],identity[1],identity[2],born,birth_day,country);if(known)end=known;
  int finished=has_player&&end&&year>(int)end;
  if(finished&&future_np&&gets32(s+153)>=0){
   put32(s+145,UINT32_MAX);put32(s+57,UINT32_MAX);s[61]=14;s[95]=1;has_player=0;finished=0;inactive[i]=2;retired++;
  }else if((future_np||np_from>(unsigned)year)&&has_player){put32(s+153,UINT32_MAX);s[95]=2;}
  if(age<(has_player?12:18)||(!has_player&&age>110)||finished||(!has_player&&np_from>(unsigned)year)){
   inactive[i]=1;hidden++;retired+=finished;
   memset(s,0,STAFF_FILE_SIZE);put32(s,i);
   for(int k=4;k<16;k+=4)put32(s+k,UINT32_MAX);
   put16(s+18,1900);put32(s+26,UINT32_MAX);put32(s+30,UINT32_MAX);put32(s+36,UINT32_MAX);s[40]=0xff;
   put32(s+57,UINT32_MAX);s[61]=14;s[95]=6;
   for(int k=97;k<=153;k+=4)put32(s+k,UINT32_MAX);
  }else{
   put16(s+24,age);
   for(int o=41;o<=70;o+=(o==41?8:o==49?13:8)){
    put16(s+o,0);put16(s+o+2,1900);put32(s+o+4,0);
   }
   if(gets32(s+57)>=0){
    put16(s+62,0);put16(s+64,year);put32(s+66,year%4==0&&(year%100!=0||year%400==0));
    int endyear=year+2,leapend=endyear%4==0&&(endyear%100!=0||endyear%400==0);
    put16(s+70,180+leapend);put16(s+72,endyear);put32(s+74,leapend);
   }
  }
 }
 touch(&merged,T_STAFF);
 for(int t=T_CLUB;t<=T_NAT_CLUB;t++){
  for(int j=0;j<count(&merged,t);j++){
   uint8_t *c=row(&merged,t,j);
   for(int o=155;o<179;o+=4){int id=gets32(c+o);if(id>=0&&((unsigned)id>=n||inactive[id]))put32(c+o,UINT32_MAX);}
   for(int o=191;o<475;o+=4){int id=gets32(c+o);if(id>=0&&((unsigned)id>=n||inactive[id]))put32(c+o,UINT32_MAX);}
   for(int o=480;o<560;o+=4){int id=gets32(c+o);if(id>=0&&((unsigned)id>=n||inactive[id]))put32(c+o,UINT32_MAX);}
  }touch(&merged,t);
 }
 for(int j=0;j<count(&merged,T_NON_PLAYER);j++)for(int o=35;o<67;o+=4){uint8_t *r=row(&merged,T_NON_PLAYER,j);int id=gets32(r+o);if(id>=0&&((unsigned)id>=n||inactive[id]==1))put32(r+o,UINT32_MAX);}
 touch(&merged,T_NON_PLAYER);free(inactive);free(ends);
 if (season_code_on()) {
  int added = oceania_records_add(&merged, (unsigned)year);
  if (added >= 0) loaded_records += added;
  loaded_records += continental_records_add(&merged);
 }
 if(!rebuild(&merged,log,sizeof log))rt_fatal("historical world rebuild: %s",log);
 merged_ok=1;
 for(int i=0;;i++){
  const char *name;const uint8_t *data;size_t size;if(!season_records_merged(i,&name,&data,&size))break;if(!data)continue;
  char path[1300];snprintf(path,sizeof path,"%s/%s",dir,name);win_memory_file(path,data,size);
 }
 fprintf(stderr,"recomp: historical world %d: %u source people, %u outside age/career window (%u documented retirements)\n",year,n,hidden,retired);
 return 1;
}
