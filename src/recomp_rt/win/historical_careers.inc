/* New-career only, before IDs become pointers and before contracts exist.
 * An incomplete or ambiguous identity/club never justifies moving a person. */
static Map career_choices;
static char (*career_labels)[104];
static uint32_t career_label_count;
static void historical_starting_careers(void)
{
 map_free(&career_choices);free(career_labels);career_labels=NULL;career_label_count=0;
 char path[1600];snprintf(path,sizeof path,"%s/HistoricalCareers/careers.tsv",win_game_dir);
 FILE *f=host_fopen(path,"rb");if(!f)return;
 uint32_t staff=rd32(g_mem,STAFF),sn=rd32(g_mem,STAFF_N),cb=rd32(g_mem,0xae23b4u),nc=rd32(g_mem,0xae235cu),nb=rd32(g_mem,0xae23a8u),nn=rd32(g_mem,0xae2350u);
 uint32_t *chosen=calloc(sn?sn:1,sizeof *chosen),*joined=calloc(sn?sn:1,sizeof *joined);Map destinations={0};
 career_labels=calloc(nc?nc:1,sizeof *career_labels);
 if(!chosen||!joined||!career_labels||!map_init(&destinations,nc*2u)||!map_init(&career_choices,(size_t)count+sn+1024u)){free(chosen);free(joined);fclose(f);rt_fatal("cannot index career destinations");}
 career_label_count=nc;
 char key[416];
 for(uint32_t i=0;i<nc;i++){
  uint32_t c=cb+i*581,ni=rd32(g_mem,c+83);
  if(ni>=nn||!string_at(c+4)||!string_at(nb+ni*290+4))continue;
  snprintf(career_labels[i],52,"%.51s",win_str(c+4));snprintf(career_labels[i]+52,52,"%.51s",win_str(nb+ni*290+4));
  pair_key(key,win_str(c+4),win_str(nb+ni*290+4));if(!map_put(&destinations,key,i+1))rt_fatal("cannot index career club");
  if(string_at(c+56)&&*win_str(c+56)){pair_key(key,win_str(c+56),win_str(nb+ni*290+4));if(!map_put(&destinations,key,i+1))rt_fatal("cannot index career club alias");}
 }
 StartDate date={season_start_year(),1,1};start_date_read(season_start_year(),&date);
 unsigned when=(unsigned)(date.year*10000+date.month*100+date.day),matched=0,moved=0,deferred=0;
 char line[1024];
 while(fgets(line,sizeof line,f)){
  if(line[0]=='#')continue;
  char *v[8],*p=line;unsigned n=0;v[n++]=p;
  while(*p){if(*p=='\t'){*p=0;if(n<8)v[n++]=p+1;else{n=0;break;}}if(*p=='\r'||*p=='\n'){*p=0;break;}p++;}
  if(n!=8)continue;
  unsigned from=(unsigned)strtoul(v[4],NULL,10),to=(unsigned)strtoul(v[5],NULL,10);
  if(when<from||when>=to)continue;
  pair_key(key,v[6],v[7]);uint32_t club=map_get(&destinations,key);
  if(!club||club==UINT32_MAX){deferred++;continue;}
  alias_key(key,v[0],(unsigned)strtoul(v[1],NULL,10),(unsigned)strtoul(v[2],NULL,10),v[3]);
  if(*key&&!map_put(&career_choices,key,club))rt_fatal("cannot index imported career");
  uint32_t id=map_get(&aliases,key);if(!id||id==UINT32_MAX||id>sn)continue;
  uint32_t s=staff+(id-1)*110;if(rd32(g_mem,s+0x61)>=rd32(g_mem,PLAYER_N))continue;
  if(chosen[id-1]&&chosen[id-1]!=club)chosen[id-1]=UINT32_MAX;else chosen[id-1]=club;
  if(!joined[id-1]||from<joined[id-1])joined[id-1]=from;
  matched++;
 }
 fclose(f);
 for(uint32_t i=0;i<sn;i++){
  uint32_t target=chosen[i];if(!target||target==UINT32_MAX)continue;
  uint32_t s=staff+i*110,old=rd32(g_mem,s+57),cid=target-1;
  if(old==cid){unsigned at=joined[i];date_set(s+62,(int)(at/10000),doy((int)(at/10000),(int)(at/100%100),(int)(at%100)));continue;}
  uint32_t c=cb+cid*581,slot=0;
  for(unsigned o=215;o<415;o+=4){if(rd32(g_mem,c+o)==i){slot=c+o;break;}if(!slot&&rd32(g_mem,c+o)==UINT32_MAX)slot=c+o;}
  if(!slot){deferred++;continue;}
  /* Keep the two directions consistent. No saved staff IDs are touched. */
  if(old<nc)for(unsigned o=215;o<415;o+=4)if(rd32(g_mem,cb+old*581+o)==i)wr32(g_mem,cb+old*581+o,UINT32_MAX);
  wr32(g_mem,slot,i);wr32(g_mem,s+57,cid);g_mem[s+61]=11;
  unsigned at=joined[i];date_set(s+62,(int)(at/10000),doy((int)(at/10000),(int)(at/100%100),(int)(at%100)));moved++;
 }
 map_free(&destinations);free(chosen);free(joined);
 fprintf(stderr,"recomp: new-career timeline %04d-%02d-%02d: %u observations matched, %u club moves, %u unavailable/ambiguous destinations deferred; saves unchanged\n",date.year,date.month,date.day,matched,moved,deferred);
}
static uint32_t historical_career_club(const uint8_t *r)
{
 if(!career_labels)return 0;
 char key[416],full[106];snprintf(full,sizeof full,"%.51s %.51s",r+32,r+84);
 alias_key(key,full,get16(r+188),get16(r+190),(char *)r+300);
 uint32_t choice=map_get(&career_choices,key);
 if(!choice&&r[136]){alias_key(key,(char *)r+136,get16(r+188),get16(r+190),(char *)r+300);choice=map_get(&career_choices,key);}
 if(!choice||choice==UINT32_MAX||choice>career_label_count)return choice==UINT32_MAX?UINT32_MAX:0;
 pair_key(key,career_labels[choice-1],career_labels[choice-1]+52);
 uint32_t club=map_get(&clubs,key);return club?club:UINT32_MAX;
}
