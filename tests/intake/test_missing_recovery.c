#define main snapshot_harness_main
#include "test_runtime.c"
#undef main
static void polls(unsigned n){while(n--)historical_intake_reconcile_poll(rt_site_main_poll);}
static void write_pack(const char *path,uint8_t *rows,unsigned n,int damage)
{
 uint8_t h[24]={0};memcpy(h,"BOSINPK1",8);wr32(h,8,1);wr32(h,12,n);wr32(h,16,432);wr32(h,20,crc(rows,n*432)+(damage!=0));
 FILE *f=fopen(path,"wb");assert(f);assert(fwrite(h,1,24,f)==24&&fwrite(rows,432,n,f)==n);fclose(f);
}
int main(void)
{
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();
 const char *first[]={"Francesco","Late","Existing","Missing","Failure","Leo","Alexandros"};
 const char *last[]={"Camarda","July","Player","Club","Retry","Messi","Papadopoulos"};
 names(0,first,7);names(1,last,7);
 wr16(g_mem,STAFF_BASE+0x12,1988);wr16(g_mem,STAFF_BASE+0x10,69);wr32(g_mem,STAFF_BASE+0x14,1);wr32(g_mem,STAFF_BASE+0x1a,NATION);
 wr16(g_mem,PLAYER_BASE+5,143);g_mem[PLAYER_BASE+0x23]=27;uint8_t original[70];memcpy(original,g_mem+PLAYER_BASE,70);
 uint8_t rows[7*432];
 record(rows,1,"Leo","Messi",1987,174,"AC Milan");
 record(rows+432,2,"Alexandros","Papadopoulos",1985,16,"AC Milan");
 record(rows+864,3,"Existing","Player",1988,69,"AC Milan");
 record(rows+1296,4,"Late","July",2010,183,"AC Milan");
 record(rows+1728,5,"Failure","Retry",1980,8,"AC Milan");
 record(rows+2160,6,"Existing","Player",1990,69,"");memset(rows+2160+248,0,52);rows[2160+430]='F';rows[2160+431]='A'; /* real homonym, free agent */
 record(rows+2592,7,"Existing","Player",1991,69,"AC Milan");wr32(rows+2592,192,1); /* estimated DOB must not duplicate a namesake */
 uint8_t retired[32]={5};assert(intake_ledger_record(retired,30));intake_ledger_seal();
 char path[]="/tmp/missing-recovery-XXXXXX";int fd=mkstemp(path);assert(fd>=0);close(fd);write_pack(path,rows,7,0);setenv("RECOMP_INTAKE_PACK",path,1);
 mutate_existing=1;date(2015,200);
 historical_intake_loading(1);historical_intake_loaded();polls(10);assert(!regen_calls);
 historical_intake_loading(0);historical_intake_reconcile_poll(0);assert(!regen_calls);
 historical_intake_processing(1);historical_intake_processing(1);polls(100);assert(!regen_calls);historical_intake_processing(0);polls(100);assert(!regen_calls);historical_intake_processing(0);
 player_bytes=70;polls(2);assert(!regen_calls);polls(100);
 assert(!regen_calls&&rd32(g_mem,0xae236c)==1); /* never write past actual allocation */
 player_bytes=64u*70u;date(2015,201);historical_intake_day();polls(100);
 assert(regen_calls==3&&rd32(g_mem,0xae236c)==4);assert(!memcmp(original,g_mem+PLAYER_BASE,70));
 uint32_t leo,pap,existing,homonym;uint8_t a[32]={1},b[32]={2},c[32]={3},d[32]={6};
 assert(intake_ledger_find(a,&leo)&&intake_ledger_find(b,&pap)&&intake_ledger_find(c,&existing)&&intake_ledger_find(d,&homonym));
 assert(existing==0&&leo!=pap&&homonym!=existing);
 assert(rd16(g_mem,STAFF_BASE+leo*110+0x18)==28&&rd16(g_mem,STAFF_BASE+pap*110+0x18)==30);
 assert(!rd32(g_mem,STAFF_BASE+homonym*110+0x39));
 unsigned calls=regen_calls;date(2015,202);historical_intake_day();polls(100);assert(regen_calls==(int)calls); /* repeat detects no duplicates */
 uint32_t n=intake_ledger_tail_size(),base;uint8_t *saved=malloc(n);intake_ledger_tail_write(saved);intake_ledger_reset();assert(intake_ledger_tail_split(saved,n,&base)&&intake_ledger_tail_read(saved,n,base));free(saved);
 historical_intake_reset();historical_intake_loaded();polls(100);assert(regen_calls==(int)calls); /* ledger survives reload */
 /* Invalid CA recovery must restore only the CA, not raw skills or PA.
  * Exercise both screenshot signatures and the valid developed-value guard. */
 for(unsigned pass=0;pass<3;pass++){
  int bad_ca=pass==0?-32:pass==1?-21152:167;
  wr16(g_mem,PLAYER_BASE+5,(unsigned)bad_ca);memcpy(original,g_mem+PLAYER_BASE,70);
  historical_intake_reset();historical_intake_loaded();polls(100);
  if(pass<2)wr16(original,5,120); /* record()'s verified source CA */
  assert(!memcmp(original,g_mem+PLAYER_BASE,70));
 }
 /* A later catalogue generation adds a 35-year-old, no birthday/window gate. */
 record(rows+1296,4,"Late","July",1980,183,"AC Milan");
 char second[]="/tmp/missing-next-XXXXXX";fd=mkstemp(second);assert(fd>=0);close(fd);write_pack(second,rows,7,0);setenv("RECOMP_INTAKE_PACK",second,1);
 date(2015,203);historical_intake_day();polls(100);assert(regen_calls==(int)calls+1);
 /* Corrupt generation cannot mutate the world or replace its valid ledger. */
 char bad[]="/tmp/missing-bad-XXXXXX";fd=mkstemp(bad);assert(fd>=0);close(fd);write_pack(bad,rows,7,1);setenv("RECOMP_INTAKE_PACK",bad,1);
 date(2015,204);historical_intake_day();polls(100);assert(regen_calls==(int)calls+1&&rd32(g_mem,0xae236c)==5);
 assert(!memcmp(original,g_mem+PLAYER_BASE,70));
 /* Short surname-only nickname: exact birthday/nation must prevent a duplicate. */
 game_on=0;assert(historical_intake_reload());game_on=1;intake_ledger_reset();club_teams_reset();setup();
 strcpy((char*)g_mem+0x1700000+2*60,"");strcpy((char*)g_mem+0x1701000+2*60,"Li");
 wr16(g_mem,STAFF_BASE+18,1988);wr16(g_mem,STAFF_BASE+16,69);wr32(g_mem,STAFF_BASE+20,1);wr32(g_mem,STAFF_BASE+0x1a,NATION);
 record(rows,1,"","Li",1988,69,"AC Milan");write_pack(path,rows,1,0);setenv("RECOMP_INTAKE_PACK",path,1);date(2015,200);
 historical_intake_loaded();polls(100);assert(regen_calls==(int)calls+1&&rd32(g_mem,0xae236c)==1);
 /* General spelling variants and verified native Sarr alias. Recovery must
  * record the existing identity without changing any of its attributes. */
 const char *native_first[]={"John Paul","Lino","Mohamud"},*native_last[]={"Example","Marzoratti","Sarr"};
 const char *source_first[]={"John","Lino","Mohamed Adama"},*source_last[]={"Examplee","Marzorati","Sarr"};
 unsigned years[]={1988,1986,1983},days[]={69,284,356};
 for(unsigned variant=0;variant<3;variant++){
  game_on=0;assert(historical_intake_reload());game_on=1;intake_ledger_reset();club_teams_reset();setup();
  strcpy((char*)g_mem+0x1700000+2*60,native_first[variant]);strcpy((char*)g_mem+0x1701000+2*60,native_last[variant]);
  wr16(g_mem,STAFF_BASE+18,years[variant]);wr16(g_mem,STAFF_BASE+16,days[variant]);wr32(g_mem,STAFF_BASE+20,variant==0);wr32(g_mem,STAFF_BASE+0x1a,NATION);
  wr16(g_mem,PLAYER_BASE+5,143);memcpy(original,g_mem+PLAYER_BASE,70);record(rows,1,source_first[variant],source_last[variant],years[variant],days[variant],"AC Milan");
  write_pack(path,rows,1,0);setenv("RECOMP_INTAKE_PACK",path,1);date(2015,200);
  historical_intake_loaded();polls(100);assert(regen_calls==(int)calls+1&&rd32(g_mem,0xae236c)==1);
  assert(!memcmp(original,g_mem+PLAYER_BASE,70));uint32_t matched;assert(intake_ledger_find(rows,&matched)&&matched==0);
 }
 /* A verified historical person is not resurrected after his real career.
  * Before that boundary, the source club alias must resolve without editing
  * the catalogue club. Once active, his alternate live career is preserved. */
 game_on=0;assert(historical_intake_reload());game_on=1;intake_ledger_reset();club_teams_reset();setup();
 const char *legend_first[]={"Valentino","Late","Existing"},*legend_last[]={"Mazzola","July","Player"};
 names(0,legend_first,3);names(1,legend_last,3);
 strcpy((char*)g_mem+CLUB+4,"Torino");strcpy((char*)g_mem+CLUB+56,"Torino");
 record(rows,1,"Valentino","Mazzola",1919,25,"Torino FC");write_pack(path,rows,1,0);setenv("RECOMP_INTAKE_PACK",path,1);
 calls=regen_calls;date(1950,200);historical_intake_loaded();polls(100);
 assert(regen_calls==(int)calls&&rd32(g_mem,0xae236c)==1);
 date(1948,200);historical_intake_day();polls(100);
 assert(regen_calls==(int)calls+1&&rd32(g_mem,0xae236c)==2);
 uint32_t historical_id;assert(intake_ledger_find(rows,&historical_id));
 uint32_t historical_staff=STAFF_BASE+historical_id*110;assert(rd32(g_mem,historical_staff+0x39)==CLUB);
 uint8_t historical_attributes[70];memcpy(historical_attributes,g_mem+PLAYER_BASE+70,70);
 date(1950,201);historical_intake_day();polls(100);
 assert(rd32(g_mem,historical_staff+0x39)==CLUB&&!memcmp(historical_attributes,g_mem+PLAYER_BASE+70,70));
 /* Missing club must not hide an eligible person. Check a running 2002
  * career, the exact 12th birthday, and repeated scans/reloads without duplicates. */
 game_on=0;assert(historical_intake_reload());game_on=1;intake_ledger_reset();club_teams_reset();setup();
 const char *recovery_first[]={"Late","Luka","Existing"},*recovery_last[]={"July","MODRIC","Player"};
 names(0,recovery_first,3);names(1,recovery_last,3);
 strcpy((char*)g_mem+NATION+4,"Croatia");
 record(rows,1,"Luka","Modric",1985,251,"Unknown Historical Club");strcpy((char*)rows+300,"Croatia");
 record(rows+432,2,"Late","July",1990,31,"Unknown Historical Club");strcpy((char*)rows+432+300,"Croatia");
 write_pack(path,rows,2,0);setenv("RECOMP_INTAKE_PACK",path,1);
 calls=regen_calls;date(2002,30);historical_intake_loaded();polls(100);
 uint32_t missing,newborn;
 assert(regen_calls==(int)calls+1&&intake_ledger_find(rows,&missing)&&!intake_ledger_find(rows+432,&newborn));
 assert(!rd32(g_mem,STAFF_BASE+missing*110+0x39)&&g_mem[STAFF_BASE+missing*110+0x5f]==2);
 date(2002,31);historical_intake_day();polls(100);
 assert(regen_calls==(int)calls+2&&intake_ledger_find(rows+432,&newborn)&&missing!=newborn);
 assert(rd16(g_mem,STAFF_BASE+newborn*110+0x18)==12&&!rd32(g_mem,STAFF_BASE+newborn*110+0x39));
 historical_intake_reset();historical_intake_loaded();polls(100);
 assert(regen_calls==(int)calls+2&&rd32(g_mem,0xae236c)==3);
 /* A new birthday takes precedence even while the older backlog is active. */
 game_on=0;assert(historical_intake_reload());game_on=1;intake_ledger_reset();club_teams_reset();setup();
 const char *priority_first[]={"Late","Missing","Existing"},*priority_last[]={"July","Club","Player"};
 names(0,priority_first,3);names(1,priority_last,3);
 for(unsigned i=0;i<6;i++)record(rows+i*432,i+1,"Missing","Club",1980+i,1,"Unknown Historical Club");
 record(rows+6*432,7,"Late","July",1990,31,"Unknown Historical Club");
 write_pack(path,rows,7,0);setenv("RECOMP_INTAKE_PACK",path,1);
 calls=regen_calls;date(2002,30);historical_intake_loaded();
 for(unsigned i=0;i<100&&regen_calls==(int)calls;i++)polls(1);
 assert(regen_calls==(int)calls+1&&!intake_ledger_find(rows+6*432,&newborn));
 date(2002,31);historical_intake_day();
 for(unsigned i=0;i<100&&regen_calls==(int)calls+1;i++)polls(1);
 assert(regen_calls==(int)calls+2&&intake_ledger_find(rows+6*432,&newborn));
 polls(100);assert(regen_calls==(int)calls+7&&rd32(g_mem,0xae236c)==8);
 unlink(path);unlink(second);unlink(bad);historical_intake_reset();intake_ledger_reset();club_teams_reset();free(g_mem);
 puts("PASS adult Messi/Papadopoulos and later generation recovery, loading guard, exact duplicates/homonyms, retirement ledger, corrupt pack, save roundtrip and existing attributes");
 return 0;
}
