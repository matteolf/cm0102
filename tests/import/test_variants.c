#include "../../src/recomp_rt/win/player_import.c"
#include <assert.h>
const SeasonKnownDb seasons_known_dbs[]={{0}};
const int seasons_known_count=0;
const SeasonDateShifts season_date_shifts[]={{0}};
const int season_date_shifts_count=0;
static Person person(const char *first,const char *last,unsigned year,unsigned day)
{
 Person p={0};strcpy((char*)p.b+32,first);strcpy((char*)p.b+84,last);
 strcpy((char*)p.b+196,"A.C. Milan");strcpy((char*)p.b+248,"Italy");strcpy((char*)p.b+300,"Italy");
 put16(p.b+188,year);put16(p.b+190,day);put16(p.b+357,100);put16(p.b+359,160);identity(&p);return p;
}
static void check(Person *people,uint32_t n,unsigned expected)
{
 Catalog c={.p=people,.n=n};assert(consolidate_variants(&c));qsort(people,n,sizeof *people,person_cmp);
 unsigned unique=0;for(unsigned i=0;i<n;i++)if(!i||memcmp(people[i].b,people[i-1].b,32))unique++;
 assert(unique==expected);
}
int main(void)
{
 uint8_t clubs[1162]={0};put32(clubs,9);put32(clubs+581,3);
 DatabaseId lookup[]={{3,1},{9,0}};Database db={0};db.files[2].p=clubs;db.t[0]=(Table){2,0,581,1};db.ids[0]=lookup;
 assert(canonical(&db,0,9)==clubs&&canonical(&db,0,3)==clubs+581&&!canonical(&db,0,0));
 lookup[1].id=3;assert(!canonical(&db,0,3)); /* Ambiguous source ID. */
 Person a[]={person("Lino","Marzorati",1986,284),person("Lino","Marzoratti",1986,284)};
 check(a,2,1);
 Person nick_a=person("","Renato",1980,248),nick_b=person("","Renato",1981,163);
 assert(memcmp(nick_a.b,nick_b.b,32));uint8_t stable[32];memcpy(stable,nick_a.b,32);assert(identity(&nick_a)&&!memcmp(stable,nick_a.b,32));
 assert(name_identity(&nick_b,nick_b.b));memcpy(stable,nick_b.b,32);assert(identity(&nick_b)&&!memcmp(stable,nick_b.b,32));
 Person homonyms[]={person("Ismael","Kone",2002,166),person("Ismael","Kone",1988,193)};
 strcpy((char*)homonyms[0].b+300,"Canada");strcpy((char*)homonyms[1].b+300,"France");
 assert(qualified_identity(homonyms+1,homonyms[1].b));memcpy(stable,homonyms[1].b,32);assert(identity(homonyms+1)&&!memcmp(stable,homonyms[1].b,32));
 Person raw_french=homonyms[1];name_identity(&raw_french,raw_french.b);qsort(homonyms,2,sizeof *homonyms,person_cmp);
 Catalog existing={.p=homonyms,.n=2};existing_qualified_person(&existing,2,&raw_french);assert(!memcmp(raw_french.b,stable,32));
 Person b[]={person("John","Example",1986,284),person("John Paul","Example",1986,284)};
 check(b,2,1);
 Person c[]={person("John","Example",1986,284),person("John Paul","Example",1986,284),person("John Peter","Example",1986,284)};
 check(c,3,3); /* No transitive first-name guessing. */
 Person d[]={person("Lino","Marzorati",1986,284),person("Lino","Marzoratti",1986,285)};
 check(d,2,2);
 Person e[]={person("Lino","Marzorati",1986,284),person("Lino","Marzoratti",1986,284)};
 strcpy((char*)e[1].b+300,"France");check(e,2,2);
 Person f[]={person("Lino","Marzorati",1986,284),person("Lino","Marzoratti",1986,284)};
 strcpy((char*)f[1].b+196,"Other Club");check(f,2,2);
 Person g[]={person("Lino","Marzorati",1986,284),person("Lino","Marzoratti",1986,284)};
 ImportIssue decision={0};decision.corrected=g[1];put32(decision.state,1);
 Catalog edited={.p=g,.n=2,.issues=&decision,.ni=1};assert(consolidate_variants(&edited));assert(memcmp(g[0].b,g[1].b,32));
 Person ae[]={person("Joakim","Maehle",1997,139),person("Joakim","M\346hle",1997,139),
              person("Joakim","Maehle",1997,140),person("Joakim","M\346hle",1997,139)};
 for(unsigned i=0;i<3;i++)strcpy((char*)ae[i].b+300,"Denmark");
 assert(qualified_identity(ae+2,ae[2].b)&&qualified_identity(ae+3,ae[3].b));
 strcpy((char*)ae[0].b+196,"Aalborg BK");strcpy((char*)ae[1].b+196,"Other Club");
 put16(ae[0].b+357,140);
 ImportIssue club_edit={.original=ae[0],.corrected=ae[0]};
 put32(club_edit.state,1);strcpy((char*)club_edit.reason,"CLUB_AMBIGUOUS");
 Catalog nordic={.p=ae,.n=4,.issues=&club_edit,.ni=1};uint32_t removed=0;
 assert(consolidate_ae_profiles(&nordic,&removed)&&removed==1&&nordic.n==3);
 assert(!strcmp((char*)ae[0].b+84,"M\346hle")&&u16(ae[0].b+357)==140);
 assert(!(u32(ae[0].b+444)&REVIEW)&&u16(ae[1].b+190)==140);
 assert(!memcmp(club_edit.corrected.b,ae[0].b,32));
 assert(!strcmp((char*)club_edit.original.b+84,"Maehle"));
 assert(consolidate_ae_profiles(&nordic,&removed)&&!removed);
 Person h=person("Mohamud","Sarr",1983,356);strcpy((char*)h.b+300,"Senegal");assert(corrected_known_profile(&h));assert(!strcmp((char*)h.b+32,"Mohamed"));
 Person other=person("Mohamud","Sarr",1983,355);strcpy((char*)other.b+300,"Senegal");assert(!corrected_known_profile(&other));
 Person la=person("Lamine","Yamal",2007,193),lb=person("Lamine Yamal","Nasraoui Ebana",2007,193);
 strcpy((char*)la.b+300,"Spain");strcpy((char*)lb.b+300,"Spain");identity(&la);identity(&lb);assert(!memcmp(la.b,lb.b,32));
 assert(corrected_known_profile(&la));assert(!strcmp((char*)la.b+136,"Lamine Yamal"));
 Person wrong=lb;put16(wrong.b+190,194);identity(&wrong);assert(memcmp(wrong.b,la.b,32));
 Person pa=person("Alexandre","Rodrigues da Silva",1989,244),pb=person("Alexandre Rodrigues","da Silva",1989,244);
 strcpy((char*)pa.b+300,"Brazil");strcpy((char*)pb.b+300,"Brazil");identity(&pa);identity(&pb);assert(!memcmp(pa.b,pb.b,32));
 memset(pb.b+196,0,104);pb.b[430]='F';pb.b[431]='A';put32(pb.b+444,FREE_AGENT|CLUB_CONFLICT);
 uint8_t ability_before[70];memcpy(ability_before,pb.b+352,70);
 assert(corrected_known_profile(&pa)&&corrected_known_profile(&pb));assert(!strcmp((char*)pb.b+136,"Alexandre Pato"));
 assert(!strcmp((char*)pb.b+196,"Sport Club Internacional")&&!strcmp((char*)pb.b+248,"Brazil"));
 assert(!pb.b[430]&&!pb.b[431]&&!(u32(pb.b+444)&(FREE_AGENT|CLUB_CONFLICT))&&(u32(pb.b+444)&CAREER));
 assert(!memcmp(ability_before,pb.b+352,70));
 Person namesake=pb;put16(namesake.b+190,243);strcpy((char*)namesake.b+32,"Alexandre Rodrigues");strcpy((char*)namesake.b+84,"da Silva");identity(&namesake);assert(memcmp(namesake.b,pa.b,32));
 /* Legends are add-only, preserve source club, and have a reviewed lifetime. */
 Person timeline=person("Historical","Player",1950,69);put16(timeline.b+430,0x8000u|1970u);
 assert(!gold_legend_retired_before(timeline.b,1970)&&gold_legend_retired_before(timeline.b,1971));
 gold_historical_free_marker(timeline.b,1);assert(u16(timeline.b+430)==(0x8000u|1970u));
 Person marker=timeline;put16(marker.b+430,0x4146u);merge_person(&marker,&timeline);assert(u16(marker.b+430)==(0x8000u|1970u));
 Catalog legends_catalog={0};const GoldLegend *lv=gold_legends;
 Person reviewed=person(lv->first,lv->last,lv->year,lv->day);
 strcpy((char*)reviewed.b+300,lv->nation);identity(&reviewed);
 assert(gold_intake_birth_allowed(reviewed.b)&&usable_birth(&reviewed));
 assert(!gold_legend_retired_before(reviewed.b,lv->end));
 assert(gold_legend_retired_before(reviewed.b,lv->end+1));
 Person invalid=reviewed;put16(invalid.b+190,lv->day+1);assert(!gold_legend_record(invalid.b)&&gold_intake_birth_allowed(invalid.b));
 legends_catalog.legends=malloc(2*sizeof(Person));assert(legends_catalog.legends);
 legends_catalog.legends[0]=reviewed;legends_catalog.legends[1]=reviewed;legends_catalog.nlegends=2;
 assert(append_legends(&legends_catalog)&&legends_catalog.n==1);
 strcpy((char*)legends_catalog.p[0].b+196,"Existing career club");put16(legends_catalog.p[0].b+357,70);
 Person before_legend=legends_catalog.p[0];assert(append_legends(&legends_catalog));
 assert(legends_catalog.n==1&&!memcmp(&before_legend,legends_catalog.p,sizeof(Person)));
 PolicyResult cleanup;assert(automatic_catalog(&legends_catalog,&cleanup)&&legends_catalog.n==1);
 Person young_namesake=person(lv->first,lv->last,2007,66);
 strcpy((char*)young_namesake.b+300,"Colombia");identity(&young_namesake);
 legends_catalog.p[0]=young_namesake;legends_catalog.n=1;
 assert(append_legends(&legends_catalog)&&legends_catalog.n==2);
 int retained=0;for(unsigned i=0;i<2;i++)if(!memcmp(&young_namesake,legends_catalog.p+i,sizeof(Person)))retained++;
 assert(retained==1&&append_legends(&legends_catalog)&&legends_catalog.n==2);
 catalog_free(&legends_catalog);
 /* Verified multi-day source drift must become one correctly dated player,
  * keeping the strongest whole profile and independent PA. */
 Catalog av={0};assert(grow(&av,4));
 for(unsigned i=0;i<3;i++){av.p[i]=person("Francesco","Antonioli",1969,255+i);assert(qualified_identity(av.p+i,av.p[i].b));put16(av.p[i].b+357,145-i*10);put16(av.p[i].b+359,160+i*5);}
 av.p[3]=person("Paolo","Antonioli",1977,319);av.n=4;
 assert(consolidate_catalog(&av)&&av.n==2);
 unsigned found=0;for(unsigned i=0;i<av.n;i++)if(!strcmp((char*)av.p[i].b+32,"Francesco")){found++;assert(u16(av.p[i].b+190)==256&&u16(av.p[i].b+357)==145&&u16(av.p[i].b+359)==170);}
 assert(found==1);catalog_free(&av);
 Catalog manual={0};assert(grow(&manual,1));manual.p[0]=person("Francesco","Antonioli",1969,255);manual.n=1;
 manual.issues=calloc(1,sizeof *manual.issues);manual.ni=manual.issue_cap=1;manual.issues[0].original=manual.issues[0].corrected=manual.p[0];put32(manual.issues[0].state,1);
 Person explicit_edit=manual.p[0];verified_catalog_births(&manual);assert(!memcmp(&explicit_edit,manual.p,sizeof explicit_edit));
 put32(manual.issues[0].state,4);verified_catalog_births(&manual);assert(manual.n==0&&u32(manual.issues[0].state)==4);catalog_free(&manual);
 puts("PASS repeated letters, middle names, pairwise ambiguity, DOB/nation/club guards, manual decisions and verified Sarr aliases");return 0;
}
