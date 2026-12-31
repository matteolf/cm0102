#include "win/career_corrections.h"
#include "win/club_aliases.h"

/* One offline transaction; never called by the game's load path. */
static int repair_career_clubs(const char *root)
{
 char path[2000],registry[2000],temp[2040],backup[2040];
 snprintf(path,sizeof path,"%s/HistoricalCareers/careers.tsv",root);
 snprintf(registry,sizeof registry,"%s/catalog-club-aliases.tsv",root);
 FILE *source=host_fopen(path,"rb");if(!source)return 1;
 FILE *aliases=host_fopen(registry,"rb");
 typedef struct {char old[128],nation[128],parent[128];} Alias;
 Alias rows[1024];unsigned n=0;char line[2048];
 while(aliases&&n<1024&&fgets(line,sizeof line,aliases)){
  char *a=strchr(line,'\t');if(!a)continue;*a++=0;char *b=strchr(a,'\t');if(!b)continue;*b++=0;b[strcspn(b,"\r\n")]=0;
  if(strlen(line)>=128||strlen(a)>=128||strlen(b)>=128)continue;
  strcpy(rows[n].old,line);strcpy(rows[n].nation,a);strcpy(rows[n].parent,b);n++;
 }
 if(aliases){int valid=!ferror(aliases);fclose(aliases);if(!valid){fclose(source);return 0;}}
 snprintf(temp,sizeof temp,"%s.club-repair.tmp",path);FILE *out=host_fopen(temp,"wb");if(!out){fclose(source);return 0;}
 unsigned changed=0,camarda=0;int ok=1;
 while(fgets(line,sizeof line,source)){
  char original[2048];strcpy(original,line);char *fields[8];unsigned count=1;fields[0]=line;
  for(char *p=line;*p;p++)if(*p=='\t'){*p=0;if(count<8)fields[count++]=p+1;else count=9;}
  if(count==8){fields[7][strcspn(fields[7],"\r\n")]=0;
   const char *columns[]={fields[0],fields[1],fields[2],fields[3],fields[4],fields[5],fields[6],fields[7]};
   int fix_camarda=career_camarda_legacy_row(columns);
   const char *club=fields[6];
   for(unsigned i=0;i<n;i++)if(!strcmp(club,rows[i].old)&&!strcmp(fields[7],rows[i].nation)){
    club=rows[i].parent;changed++;break;
   }
   const char *translated=gold_club_translation(club,fields[7]);
   const char *nation=translated?gold_club_federation(fields[7]):fields[7];
   if(translated&&(strcmp(translated,club)||nation!=fields[7])){club=translated;changed++;}
   if(fix_camarda||club!=fields[6]){
    camarda+=fix_camarda;
    ok=fprintf(out,"%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",fields[0],fields[1],fields[2],fields[3],
               fix_camarda?CAMARDA_ACADEMY_START:fields[4],fields[5],club,nation)>0;
    if(!ok)break;
    continue;
   }
  }
  ok=fputs(original,out)!=EOF;
  if(!ok)break;
 }
 ok=ok&&!ferror(source)&&fflush(out)==0&&host_sync(out)==0;if(fclose(out))ok=0;
 if((!changed&&!camarda)||!ok){fclose(source);host_unlink(temp);return ok;}
 snprintf(backup,sizeof backup,"%s.before-club-catalog",path);HostStat status;
 if(host_stat(backup,&status)){
  FILE *saved=host_fopen(backup,"wb");if(!saved)ok=0;
  else{rewind(source);size_t bytes;while((bytes=fread(line,1,sizeof line,source)))if(fwrite(line,1,bytes,saved)!=bytes){ok=0;break;}if(ferror(source)||fflush(saved)||host_sync(saved))ok=0;if(fclose(saved))ok=0;if(!ok)host_unlink(backup);}
 }
 fclose(source);if(ok)ok=host_replace(temp,path)==0;if(!ok)host_unlink(temp);
 fprintf(stderr,"Carriere: %u riferimenti club corretti, %u righe Camarda. %s\n",changed,camarda,ok?"Correzioni salvate.":"Originale conservato.");return ok;
}

#ifdef GOLD_REPAIR_DATABASES
static int repair_database_tree(const char *root,unsigned depth)
{
 if(depth>3)return 1;char path[1800],report[512];HostStat st;
 snprintf(path,sizeof path,"%s/index.dat",root);
 if(!host_stat(path,&st)&&!st.is_dir){int ok=season_records_prepare_subteams(root,report,sizeof report);fprintf(stderr,"%s: %s\n",root,report);return ok;}
 HostDir *d=host_opendir(root);if(!d)return 1;int ok=1;const char *entry;
 while((entry=host_readdir(d)))if(entry[0]!='.'){
  snprintf(path,sizeof path,"%s/%s",root,entry);if(!host_stat(path,&st)&&st.is_dir&&!repair_database_tree(path,depth+1))ok=0;
 }host_closedir(d);return ok;
}
static int repair_installed_databases(const char *root)
{
 char path[1800],user[1500];int ok=1;
 const char *sets[]={"Data","Data-3.9.60","Data-3.9.65","Databases"};
 for(unsigned i=0;i<4;i++){snprintf(path,sizeof path,"%s/%s",root,sets[i]);if(!repair_database_tree(path,0))ok=0;}
 if(host_user_dir(user,sizeof user)){snprintf(path,sizeof path,"%s/Databases",user);if(!repair_database_tree(path,0))ok=0;}
 return ok;
}

#endif
