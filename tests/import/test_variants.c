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
 Person h=person("Mohamud","Sarr",1983,356);strcpy((char*)h.b+300,"Senegal");assert(corrected_known_profile(&h));assert(!strcmp((char*)h.b+32,"Mohamed"));
 Person other=person("Mohamud","Sarr",1983,355);strcpy((char*)other.b+300,"Senegal");assert(!corrected_known_profile(&other));
 Person la=person("Lamine","Yamal",2007,193),lb=person("Lamine Yamal","Nasraoui Ebana",2007,193);
 strcpy((char*)la.b+300,"Spain");strcpy((char*)lb.b+300,"Spain");identity(&la);identity(&lb);assert(!memcmp(la.b,lb.b,32));
 assert(corrected_known_profile(&la));assert(!strcmp((char*)la.b+136,"Lamine Yamal"));
 Person wrong=lb;put16(wrong.b+190,194);identity(&wrong);assert(memcmp(wrong.b,la.b,32));
 puts("PASS repeated letters, middle names, pairwise ambiguity, DOB/nation/club guards, manual decisions and verified Sarr aliases");return 0;
}
