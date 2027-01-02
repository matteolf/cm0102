#include "club_aliases.h"
#include <assert.h>
#include <stdio.h>
int main(void)
{
 const char *names[]={"Milan (R)","Milan (R2)","Milan (R3)","Milan (R12)","Milan U19","Milan U20","Milan U21","Milan U22","Milan U23","Milan Sub-23","Milan Under-16","Milan (U18)","Milan Reserves","Milan Primavera Two","Milan (R) Two","Milan (R) Three","Milan (R2) Two","Milan(R2)","Milan (R)Two","Milan (R) 17","Milan (R) III"};
 assert(gold_club_required_subteam("BAYER 04 LEVERKUSEN U21"));
 assert(gold_club_required_subteam("1.FC K\366ln U23"));
 assert(!gold_club_required_subteam("Milan U21"));
 char base[52];for(unsigned i=0;i<sizeof names/sizeof *names;i++){assert(gold_club_alias_base(names[i],base));assert(!strcmp(base,"Milan"));}
 const char *real[]={"Milan","Real Madrid B","Porto B","Bayern II","U19","Paris 13 Atletico","Club R3","Milan U99","Milan Two"};
 for(unsigned i=0;i<sizeof real/sizeof *real;i++)assert(!gold_club_alias_base(real[i],base));
 assert(gold_club_subsidiary_parent("River (R)","Argentina",base)&&!strcmp(base,"River Plate"));
 assert(gold_club_subsidiary_parent("Gr\352mio (R)","Brazil",base)&&!strcmp(base,"Gr\352mio"));
 assert(gold_club_subsidiary_parent("Botafogo (R)","Brazil",base)&&!strcmp(base,"Botafogo"));
 assert(gold_club_subsidiary_parent("River Plate II","Argentina",base)&&!strcmp(base,"River Plate"));
 assert(gold_club_subsidiary_parent("Club Atl\351tico Talleres II","Argentina",base)&&!strcmp(base,"Talleres de C\363rdoba"));
 assert(!gold_club_subsidiary_parent("River Plate II","Uruguay",base));
 assert(!gold_club_subsidiary_parent("Argentino de Rosario","Argentina",base));
 assert(!gold_club_subsidiary_parent("Talleres de Remedios de Escalada II","Argentina",base));
 char key[52],other[52];gold_club_parent_key("FC Porto",key);gold_club_parent_key("Futebol Clube do Porto",other);assert(!strcmp(key,other));
 gold_club_parent_key("SC Braga",key);gold_club_parent_key("Sporting Clube de Braga",other);assert(!strcmp(key,other));
 gold_club_parent_key("Brighton & Hove Albion",key);gold_club_parent_key("Brighton and Hove Albion",other);assert(!strcmp(key,other));
 /* Italian/English/German labels are one identity, never youth or Monaco FC. */
 gold_club_national_identity_key("Bayern Monaco","Germany",key);
 gold_club_national_identity_key("FC Bayern M\374nchen","Germany",other);assert(!strcmp(key,other));
 gold_club_national_identity_key("FC Bayern Munich","Germany",other);assert(!strcmp(key,other));
 gold_club_national_identity_key("FC Bayern M\303\274nchen","Germany",other);assert(!strcmp(key,other));
 assert(!gold_club_translation("Bayern Monaco U19","Germany"));
 assert(!gold_club_translation("FC Bayern Munich II","Germany"));
 assert(!gold_club_translation("Bayern Monaco","Italy"));
 assert(!gold_club_translation("AS Monaco","France"));
 assert(!gold_club_translation("TSV 1860 M\374nchen","Germany"));
 assert(!gold_club_translation("Colonia","Uruguay"));
 gold_club_national_identity_key("Colonia","Germany",key);
 gold_club_national_identity_key("1.FC K\366ln","Germany",other);assert(!strcmp(key,other));
 gold_club_national_identity_key("Inter Milan","Italy",key);
 gold_club_national_identity_key("F.C. Internazionale Milano","Italy",other);assert(!strcmp(key,other));
 gold_club_national_identity_key("Sparta Praga","Czech Republic",key);
 gold_club_national_identity_key("AC Sparta Praha","Czech Republic",other);assert(!strcmp(key,other));
 puts("Subsidiary suffixes: numbered reserves, U12-U23, Under/Sub; independent clubs preserved");
}
