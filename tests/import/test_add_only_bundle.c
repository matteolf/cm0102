#include "../../src/recomp_rt/win/player_import.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
const SeasonKnownDb seasons_known_dbs[]={{0}};
const int seasons_known_count=0;
const SeasonDateShifts season_date_shifts[]={{0}};
const int season_date_shifts_count=0;
static Person make(const char *first,const char *last,const char *common,int year,int ca)
{
 Person p={0};strcpy((char*)p.b+32,first);strcpy((char*)p.b+84,last);strcpy((char*)p.b+136,common);
 strcpy((char*)p.b+196,"Arsenal");strcpy((char*)p.b+248,"England");strcpy((char*)p.b+300,"England");
 put16(p.b+188,year);put16(p.b+190,100);put16(p.b+357,ca);put16(p.b+359,190);
 put32(p.b+432,19200101);put32(p.b+436,1920);put32(p.b+440,19200101);assert(identity(&p));return p;
}
static void test_historical_registry(const char *root)
{
 char local[1000],incoming[1000];
 snprintf(local,sizeof local,"%s/clubs-local.tsv",root);
 snprintf(incoming,sizeof incoming,"%s/clubs-new.tsv",root);
 FILE *f=fopen(local,"wb");assert(f);
 fputs("GOLDEXTRACLUBS1\nRoyal Antwerp FC\tRoyal Antwerp FC\tBelgium\t2345\n"
       "Royal Standard Club Liege\tRoyal Standard Club Liege\tBelgium\t2000\n"
       "RCD Espanyol\tRCD Espanyol\tSpain\t2000\n"
       "Royal Antwerp FC\tRoyal Antwerp FC\tFrance\t1900\n"
       "Wiener AC\tWiener AC\tAustria\t2000\n"
       "Wiener SC\tWiener SC\tAustria\t2000\n"
       "Bayern Monaco\tBayern Monaco\tGermania\t4321\n"
       "Bayern Munich\tBayern Munich\tGermany\t2000\n"
       "AS Monaco\tAS Monaco\tFrance\t2000\n"
       "Bayern Munich II\tBayern Munich II\tGermany\t2000\n",f);assert(!fclose(f));
 f=fopen(incoming,"wb");assert(f);
 fputs("GOLDEXTRACLUBS1\nRoyal Antwerp F.C.\tRoyal Antwerp F.C.\tBelgium\t2000\n"
       "Royal Standard Club Li\350ge\tRoyal Standard Club Li\350ge\tBelgium\t2000\n"
       "R.C.D. Espanyol\tR.C.D. Espanyol\tSpain\t2000\n"
       "FC Bayern M\303\274nchen\tFC Bayern M\303\274nchen\tGermany\t2000\n",f);assert(!fclose(f));
 for(int pass=0;pass<2;pass++){
  assert(player_import_merge_historical_clubs(incoming,local));
  HistoricalClubEntry *rows=calloc(2048,sizeof *rows);assert(rows);
  size_t count=0;f=fopen(local,"rb");assert(f);
  assert(read_historical_clubs(f,rows,&count));assert(!fclose(f));assert(count==9);
  assert(!strcmp(rows[0].name,"Royal Antwerp F.C.")&&strstr(rows[0].line,"2345"));
  assert(!strcmp(rows[1].name,"Royal Standard Club Li\350ge"));
  assert(!strcmp(rows[2].name,"R.C.D. Espanyol"));
  assert(!strcmp(rows[3].name,"Royal Antwerp FC")&&!strcmp(rows[3].nation,"France"));
  assert(!strcmp(rows[4].name,"Wiener AC")&&!strcmp(rows[5].name,"Wiener SC"));
  assert(!strcmp(rows[6].name,"Bayern Munich")&&!strcmp(rows[6].nation,"Germany")&&strstr(rows[6].line,"4321"));
  assert(!strcmp(rows[7].name,"AS Monaco")&&!strcmp(rows[8].name,"Bayern Munich II"));
  free(rows);
 }
}
int main(void)
{
 char root[]="/tmp/gold-early-bundle-XXXXXX";assert(mkdtemp(root));assert(!setenv("RECOMP_PLAYER_IMPORT_DIR",root,1));test_historical_registry(root);
 char bundle[1000],report[1000],mark[1000];snprintf(bundle,sizeof bundle,"%s/EarlyFootballImports",root);assert(mkdirs(bundle));
 Person original=make("William Henry","Meredith","Billy Meredith",1874,120);
 Catalog local={0};assert(grow(&local,1));local.p[local.n++]=original;uint32_t ready;assert(save_catalog(root,&local,&ready));catalog_free(&local);
 Catalog incoming={0};assert(grow(&incoming,2));incoming.p[incoming.n++]=make("Billy","Meredith","",1874,198);incoming.p[incoming.n++]=make("Alex","James","",1901,170);
 assert(save_catalog(bundle,&incoming,&ready));catalog_free(&incoming);
 assert(player_import_install_bundle(bundle,report,sizeof report));assert(load_catalog(root,&local));assert(local.n==2);
 Person added={0};for(unsigned i=0;i<local.n;i++){
  if(!strcmp((char*)local.p[i].b+84,"Meredith"))assert(!memcmp(local.p+i,&original,sizeof original));else added=local.p[i];
 }
 snprintf(mark,sizeof mark,"%s/installed-early-football-bundle",root);assert(!access(mark,F_OK));
 snprintf(mark,sizeof mark,"%s/installed-bundle",root);assert(access(mark,F_OK));
 snprintf(mark,sizeof mark,"%s/installed-historical-bundle",root);assert(access(mark,F_OK));
 /* Persist a local deletion, then deliver a changed factory generation. */
 local.p[0]=original;local.n=1;local.issues=calloc(1,sizeof *local.issues);assert(local.issues);local.ni=local.issue_cap=1;
 memcpy(local.issues[0].key,added.b,32);local.issues[0].original=added;local.issues[0].corrected=added;put32(local.issues[0].state,4);
 assert(save_catalog(root,&local,&ready));catalog_free(&local);
 assert(load_catalog(bundle,&incoming));for(unsigned i=0;i<incoming.n;i++)put16(incoming.p[i].b+357,199);
 assert(save_catalog(bundle,&incoming,&ready));catalog_free(&incoming);
 assert(player_import_install_bundle(bundle,report,sizeof report));assert(load_catalog(root,&local));assert(local.n==1&&!memcmp(local.p,&original,sizeof original));catalog_free(&local);

 /* A new factory revision may correct only an untouched factory free agent. */
 assert(load_catalog(bundle,&incoming));Person newcomer=make("New","Actor","",1902,90);
 memset(newcomer.b+196,0,104);put32(newcomer.b+444,FREE_AGENT);
 assert(grow(&incoming,incoming.n+1));incoming.p[incoming.n++]=newcomer;
 assert(save_catalog(bundle,&incoming,&ready));catalog_free(&incoming);
 assert(player_import_install_bundle(bundle,report,sizeof report));assert(load_catalog(root,&local));assert(local.n==2);catalog_free(&local);
 assert(load_catalog(bundle,&incoming));for(unsigned i=0;i<incoming.n;i++)if(!strcmp((char*)incoming.p[i].b+84,"Actor")){
  strcpy((char*)incoming.p[i].b+196,"Unlisted FC");strcpy((char*)incoming.p[i].b+248,"England");put32(incoming.p[i].b+444,0);
 }
 assert(save_catalog(bundle,&incoming,&ready));catalog_free(&incoming);
 assert(player_import_install_bundle(bundle,report,sizeof report));assert(strstr(report,"1 club corretti"));assert(load_catalog(root,&local));assert(local.n==2);
 for(unsigned i=0;i<local.n;i++)if(!strcmp((char*)local.p[i].b+84,"Actor")){assert(!strcmp((char*)local.p[i].b+196,"Unlisted FC"));assert(u16(local.p[i].b+357)==90);}catalog_free(&local);
 /* A revised shipped estimate updates only the exact untouched baseline. */
 assert(load_catalog(bundle,&incoming));for(unsigned i=0;i<incoming.n;i++)if(!strcmp((char*)incoming.p[i].b+84,"Actor")){put16(incoming.p[i].b+357,150);put16(incoming.p[i].b+359,180);incoming.p[i].b[400]=17;}
 assert(save_catalog(bundle,&incoming,&ready));catalog_free(&incoming);
 assert(player_import_install_bundle(bundle,report,sizeof report));assert(strstr(report,"1 profili rivalutati"));assert(load_catalog(root,&local));
 for(unsigned i=0;i<local.n;i++)if(!strcmp((char*)local.p[i].b+84,"Actor")){assert(u16(local.p[i].b+357)==150);assert(u16(local.p[i].b+359)==180);assert(local.p[i].b[400]==17);put16(local.p[i].b+357,151);}
 assert(save_catalog(root,&local,&ready));catalog_free(&local);
 assert(load_catalog(bundle,&incoming));for(unsigned i=0;i<incoming.n;i++)if(!strcmp((char*)incoming.p[i].b+84,"Actor"))put16(incoming.p[i].b+357,160);
 assert(save_catalog(bundle,&incoming,&ready));catalog_free(&incoming);
 assert(player_import_install_bundle(bundle,report,sizeof report));assert(load_catalog(root,&local));
 for(unsigned i=0;i<local.n;i++)if(!strcmp((char*)local.p[i].b+84,"Actor"))assert(u16(local.p[i].b+357)==151);
 catalog_free(&local);
 puts("PASS add-only aliases, manual decisions, independent markers and exact-baseline club corrections");return 0;
}
