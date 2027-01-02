/* Artificial overflow/youth club labels. A suffix alone is never a parent:
 * callers must resolve exactly one senior club in the same nation. */
#ifndef GOLD_CLUB_ALIASES_H
#define GOLD_CLUB_ALIASES_H
#include <ctype.h>
#include <string.h>
#include <strings.h>
#include "club_name_case.h"
/* These two subsidiary names supply required club keys in the 3.9.68
 * executable. They must survive file preparation in both programs. */
static inline int gold_club_required_subteam(const char *name)
{
 return !strcasecmp(name, "1.FC K\366ln U23") || !strcasecmp(name, "Bayer 04 Leverkusen U21");
}
static inline int gold_club_alias_base(const char *name,char out[52])
{
 size_t n=strlen(name);if(n>51)return 0;
 while(n&&isspace((unsigned char)name[n-1]))n--;
 /* Number words qualify an existing subsidiary suffix; never strip a real
  * club ending in Two/Three without R, Reserve or an Under category. */
 static const char *const numbers[]={"One","Two","Three","Four","Five","Six","Seven","Eight","Nine","Ten","II","III","IV","V"};
 for(unsigned i=0;i<sizeof numbers/sizeof *numbers;i++){
  size_t len=strlen(numbers[i]);if(n>len&&!strncasecmp(name+n-len,numbers[i],len)){
   char prefix[52];memcpy(prefix,name,n-len);prefix[n-len]=0;
   if(gold_club_alias_base(prefix,out))return 1;
  }
 }
 size_t numeric=n;while(numeric&&isdigit((unsigned char)name[numeric-1]))numeric--;
 if(numeric&&numeric<n){char prefix[52];memcpy(prefix,name,numeric);prefix[numeric]=0;if(gold_club_alias_base(prefix,out))return 1;}
 static const char *const labels[]={" Reserves"," Reserve"," Riserve"," Reserva"," Primavera Two"," Primavera"};
 for(unsigned i=0;i<sizeof labels/sizeof *labels;i++){
  size_t len=strlen(labels[i]);if(n>len&&!strncasecmp(name+n-len,labels[i],len)){memcpy(out,name,n-len);out[n-len]=0;return 1;}
 }
 size_t end=n;if(n&&name[n-1]==')')n--;
 size_t digits=n;while(digits&&isdigit((unsigned char)name[digits-1]))digits--;
 size_t start=digits;int reserve=0;
 if(digits&&tolower((unsigned char)name[digits-1])=='r' && end&&name[end-1]==')'){
  reserve=1;start=digits-1;if(!start||name[start-1]!='(')return 0;start--;
 }else{
  if(n==digits)return 0;
  unsigned age=0;for(size_t i=digits;i<n;i++)age=age*10+(unsigned)(name[i]-'0');
  if(age<12||age>23)return 0;
  while(start&&(name[start-1]==' '||name[start-1]=='-'))start--;
  if(start>=5&&!strncasecmp(name+start-5,"under",5))start-=5;
  else if(start>=3&&!strncasecmp(name+start-3,"sub",3))start-=3;
  else if(start&&tolower((unsigned char)name[start-1])=='u')start--;
  else return 0;
  if(start&&name[start-1]=='(')start--;
 }
 if(!start||(!reserve&&!isspace((unsigned char)name[start-1])))return 0;
 while(start&&isspace((unsigned char)name[start-1]))start--;
 if(!start)return 0;
 memcpy(out,name,start);out[start]=0;return 1;
}
/* Strict spelling variants only, used for preventing duplicate catalogue rows.
 * Unlike a parent key, this never drops club prefixes or year/age suffixes. */
static inline void gold_club_identity_key(const char *s,char out[52])
{
 unsigned n=0;
 for(;*s&&n<51;s++){
  unsigned c=(unsigned char)*s;
  /* Shipped registries are UTF-8 while native database fields are CP1252.
   * Fold Latin-1 UTF-8 sequences before the existing CP1252 comparison. */
  if((c==0xc2||c==0xc3)&&((unsigned char)s[1]&0xc0)==0x80){
   c=((c&0x1f)<<6)|((unsigned char)s[1]&0x3f);s++;
  }
  c=gold_club_lower(c);
  if(c=='.'||c==' '||c=='-'||c=='\''||c==0x92)continue;
  if(c>=0xe0&&c<=0xe5)c='a';else if(c==0xe7)c='c';
  else if(c>=0xe8&&c<=0xeb)c='e';else if(c>=0xec&&c<=0xef)c='i';
  else if(c==0xf1)c='n';else if(c>=0xf2&&c<=0xf6)c='o';
  else if(c>=0xf9&&c<=0xfc)c='u';
  out[n++]=(char)c;
 }
 out[n]=0;
}
/* Closed list of full-club translations; never match a city alone or remove
 * reserve/age suffixes. Names and nations are CP1252, as are database fields.
 * A translated name has one canonical spelling within its federation. */
static inline const char *gold_club_federation(const char *nation)
{
 static const char *const pairs[][2]={
  {"Germania","Germany"},{"Deutschland","Germany"},{"Italia","Italy"},
  {"Spagna","Spain"},{"Portogallo","Portugal"},{"Repubblica Ceca","Czech Republic"},
  {"Czechia","Czech Republic"}
 };
 for(unsigned i=0;i<sizeof pairs/sizeof *pairs;i++)if(!strcasecmp(nation,pairs[i][0]))return pairs[i][1];
 return nation;
}
static inline const char *gold_club_translation(const char *name,const char *nation)
{
 static const struct {const char *nation,*country_alias,*canonical,*keys[10];} clubs[]={
  {"Germany","Germania","Bayern Munich",{"fcbayernmunchen","bayernmunchen","bayernmunich","fcbayernmunich","bayernmonaco","fcbayernmonaco","bayernmonacodibaviera","bayern"}},
  {"Germany","Germania","1. FC Koln",{"1fckoln","fckoln","1fccologne","fccologne","cologne","colonia","fccolonia","1fccolonia"}},
  {"Germany","Germania","Borussia Monchengladbach",{"borussiamonchengladbach","borussiamgladbach","borussiamoenchengladbach"}},
  {"Czech Republic","Repubblica Ceca","AC Sparta Praha",{"acspartapraha","acspartaprag","spartapraha","spartaprague","spartaprag","spartapraga","acspartaprague","acspartapraga"}},
  {"Spain","Spagna","R.C.D. Espanyol",{"rcdespanyol","espanyol","espanyolbarcelona","rcdespanyolbarcelona"}},
  {"Italy","Italia","F.C. Internazionale Milano",{"fcinternazionalemilano","fcinternazionalemilan","internazionale","intermilan","intermilano","internazionalemilan","internazionalemilano","inter"}},
  {"Portugal","Portogallo","Sporting CP",{"sportingcp","sportingportugal","sportinglisbon","sportinglisboa","sportinglisbona"}}
 };
 char k[52];gold_club_identity_key(name,k);
 for(unsigned i=0;i<sizeof clubs/sizeof *clubs;i++){
  if(strcasecmp(nation,clubs[i].nation)&&strcasecmp(nation,clubs[i].country_alias)&&
     !(i<3&&!strcasecmp(nation,"Deutschland"))&&
     !(i==3&&!strcasecmp(nation,"Czechia")))continue;
  for(unsigned j=0;j<10&&clubs[i].keys[j];j++)if(!strcmp(k,clubs[i].keys[j]))return clubs[i].canonical;
 }
 return NULL;
}
static inline void gold_club_national_identity_key(const char *name,const char *nation,char out[52])
{
 const char *canonical=gold_club_translation(name,nation);
 gold_club_identity_key(canonical?canonical:name,out);
}
static inline void gold_club_parent_key(const char *s,char out[52])
{
 char word[52];unsigned used=0,n=0;
 for(unsigned i=0;;i++){
  unsigned ch=(unsigned char)s[i];if(ch=='.')continue;
  if(isalnum(ch)||ch>=128){
   ch=(unsigned)tolower(ch);
   switch(ch){case 0xc0:case 0xc1:case 0xc2:case 0xc3:case 0xc4:case 0xc5:case 0xe0:case 0xe1:case 0xe2:case 0xe3:case 0xe4:case 0xe5:ch='a';break;
   case 0xc8:case 0xc9:case 0xca:case 0xcb:case 0xe8:case 0xe9:case 0xea:case 0xeb:ch='e';break;
   case 0xcc:case 0xcd:case 0xce:case 0xcf:case 0xec:case 0xed:case 0xee:case 0xef:ch='i';break;
   case 0xd2:case 0xd3:case 0xd4:case 0xd5:case 0xd6:case 0xf2:case 0xf3:case 0xf4:case 0xf5:case 0xf6:ch='o';break;
   case 0xd9:case 0xda:case 0xdb:case 0xdc:case 0xf9:case 0xfa:case 0xfb:case 0xfc:ch='u';break;
   case 0xc7:case 0xe7:ch='c';break;case 0xd1:case 0xf1:ch='n';break;}
   if(n<51)word[n++]=(char)ch;
  }else{
   word[n]=0;
   static const char *const ignore[]={"asd","usd","us","gs","fc","afc","ac","cd","cf","sc","ud","sl","cs","fk","sk","sv","hnk","nk","ca","cr","se","fr","clube","club","futebol","football","de","do","da","das","dos","and","e","regatas","esporte","esportiva","sociedade","sport","associacao","oaf","scu","sg","ec","rcd"};
   int skip=0;for(unsigned j=0;j<sizeof ignore/sizeof *ignore;j++)if(!strcmp(word,ignore[j]))skip=1;
   if(!skip)for(unsigned j=0;j<n&&used<51;j++)out[used++]=word[j];n=0;
   if(!ch)break;
  }
 }
 out[used]=0;
 /* Established language variants of the same club, never a fuzzy prefix. */
 static const char *const aliases[][2]={{"bayernmunich","bayernmunchen"},{"bayernmonaco","bayernmunchen"},{"bayernmonacodibaviera","bayernmunchen"},{"spartapraga","spartaprague"},{"sportinglisbon","sportingcp"},{"sportinglisboa","sportingcp"},{"sportinglisbona","sportingcp"},{"intermilano","internazionale"},{"internazionalemilano","internazionale"},{"spartaprag","spartaprague"},{"olympiacospireaus","olympiacospiraeus"},{"athleticbilbao","athletic"},{"espanyolbarcelona","espanyol"},{"botafogoriojaneiro","botafogo"},{"palmeirassaopaulo","palmeiras"},{"atleticoriverplate","riverplate"},{"coritibafootball","coritiba"},{"hkhongkong","hk"},{"sportingportugal","sportingcp"},{"sportingbraga","braga"},{"uniaotorreense","torreense"},{"1fsvmainz05","fsvmainz05"},{"inter","internazionale"},{"intermilan","internazionale"},{"internazionalemilan","internazionale"},{"levadiatallin","levadiatallinn"},{"tallinnalevadia","levadiatallinn"},{"floratallin","floratallinn"},{"tallinnaflora","floratallinn"},{"cova piedade","covapiedade"},{"cova dapiedade","covapiedade"},{"desportivocovapiedade","covapiedade"},{"atleticoosasuna","osasuna"},{"athleticoparanaense","atleticoparanaense"},{"desportivoaves","aves"},{"alavesdeportivo","alaves"},{"deportivoalaves","alaves"},{"rbbragantino","redbullbragantino"},{"realceltavigo","celtavigo"},{"spartapraha","spartaprague"}};
 for(unsigned i=0;i<sizeof aliases/sizeof *aliases;i++)if(!strcmp(out,aliases[i][0])){strcpy(out,aliases[i][1]);break;}
}

/* The Argentine reserve competition is also labelled II in imported data.
 * Use verified club names rather than treating every II side as a reserve. */
static inline int gold_club_subsidiary_parent(const char *name,const char *nation,char out[52])
{
 if(!strcasecmp(nation,"Argentina")){
  static const char *const reserves[][2]={
   {"AA Argentinos Juniors II","Argentinos Juniors"},
   {"CA Boca Juniors II","Boca Juniors"},
   {"CA Independiente II","Independiente"},
   {"CA Lan\372s II","Lan\372s"},
   {"CA Rosario Central II","Rosario Central"},
   {"CA Uni\363n (Santa Fe) II","Uni\363n de Santa F\351"},
   {"CA V\351lez Sarsfield II","V\351lez Sarsfield"},
   {"CD Godoy Cruz Antonio Tomba II","Godoy Cruz Antonio Tomba"},
   {"CSD Defensa y Justicia II","Defensa y Justicia"},
   {"Club Atl\351tico Boca Juniors II","Boca Juniors"},
   {"Club Atl\351tico Newell's Old Boys II","Newell's Old Boys"},
   {"Club Atl\351tico Talleres II","Talleres de C\363rdoba"},
   {"Club Estudiantes de La Plata II","Estudiantes de La Plata"},
   {"Racing Club II","Racing Club"},
   {"River Plate II","River Plate"},
   {"San Lorenzo de Almagro II","San Lorenzo de Almagro"},
  };
  for(unsigned i=0;i<sizeof reserves/sizeof *reserves;i++){
   if(!strcasecmp(name,reserves[i][0])){
    strcpy(out,reserves[i][1]);
    return 1;
   }
  }
  if(gold_club_alias_base(name,out)){
   if(!strcasecmp(out,"River"))strcpy(out,"River Plate");
   return 1;
  }
  return 0;
 }
 return gold_club_alias_base(name,out);
}

#endif
