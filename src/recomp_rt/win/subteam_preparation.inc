/* Permanent file preparation. Never rebase an active game's club block. */
#include "club_aliases.h"
#include "subteam_preparation.h"
#include "seasons_zip.h"
#include "club_teams.h"
#include "youth_leagues_runtime.h"
static int subteam_prepare_busy;
static void subteam_ref(uint8_t *p,const int *map,int n)
{int v=gets32(p);if(v>=0&&v<n)put32(p,(uint32_t)map[v]);}
static int subteam_copy(const char *a,const char *b)
{
 FILE *in=host_fopen(a,"rb"),*out=in?host_fopen(b,"wb"):NULL;if(!out){if(in)fclose(in);return 0;}
 uint8_t bytes[65536];size_t n;int ok=1;while((n=fread(bytes,1,sizeof bytes,in)))if(fwrite(bytes,1,n,out)!=n){ok=0;break;}
 ok=ok&&!ferror(in)&&!fflush(out)&&!host_sync(out);fclose(in);if(fclose(out))ok=0;if(!ok)host_unlink(b);return ok;
}
static int subteam_origin(Db *db,const char *dir,const char *club,const char *staff)
{
 char path[1800];snprintf(path,sizeof path,"%s/gold-subteams-origin",dir);FILE *f=host_fopen(path,"wb");if(!f)return 0;
 int ok=fprintf(f,"GOLDSUBTEAMS2\n%s %s\n",club,staff)>0;
 const char *names[]={db->index_name,db->files[db->e[T_CLUB].file].name,db->files[db->e[T_STAFF].file].name};
 for(int i=0;i<3&&ok;i++){char table[1800];HostStat st;snprintf(table,sizeof table,"%s/%s",dir,names[i]);ok=!host_stat(table,&st);if(ok)ok=fprintf(f,"%s %"PRIu64" %"PRId64"\n",names[i],st.size,st.mtime)>0;}
 if(fflush(f)||host_sync(f))ok=0;if(fclose(f))ok=0;return ok;
}
int season_records_prepare_subteams(const char *dir,char *report,size_t room)
{
 char original_club[65],original_staff[65];
 if(subteam_prepare_busy)return 0;
 if(gold_subteams_original(dir,original_club,original_staff)){snprintf(report,room,"Preparazione club secondari gia aggiornata.");return 1;}
 Db db={0};char log[512];if(!db_read(&db,dir,log,sizeof log)){snprintf(report,room,"%s",log);db_free(&db);return 0;}
 subteam_prepare_busy=1;int ok=0,n=count(&db,T_CLUB),nat=count(&db,T_NAT_CLUB),removed=0;int *parent=malloc((size_t)(n+nat)*sizeof *parent),*map=malloc((size_t)(n+nat)*sizeof *map);
 uint8_t *assigned=calloc((size_t)count(&db,T_STAFF)+1,1);if(!parent||!map||!assigned)goto done;
 for(int i=0;i<n+nat;i++)parent[i]=i;
 for(int i=0;i<n;i++)if(gets32(row(&db,T_CLUB,i))!=i)goto done;
 for(int i=0;i<nat;i++)if(gets32(row(&db,T_NAT_CLUB,i))!=n+i)goto done;
 for(int i=0;i<n;i++){
  uint8_t *c=row(&db,T_CLUB,i);char name[52],base[52],key[52];field(c+4,51,name);
  int nation_id=gets32(c+83);char nation[52]="";
  if(nation_id>=0&&nation_id<count(&db,T_NATION))field(row(&db,T_NATION,nation_id)+4,51,nation);
  if(!gold_club_subsidiary_parent(name,nation,base) || gold_club_required_subteam(name))continue;
  gold_club_parent_key(base,key);
  int found=-1,matches=0;
  for(int j=0;j<n;j++){
   uint8_t *p=row(&db,T_CLUB,j);char full[52],shortname[27],candidate[52],unused[52];
   if(i==j||gets32(p+83)!=gets32(c+83))continue;field(p+4,51,full);if(gold_club_subsidiary_parent(full,nation,unused))continue;
   field(p+56,26,shortname);
   if(!strcasecmp(full,base)||!strcasecmp(shortname,base)){found=j;matches=1;break;}
   gold_club_parent_key(full,candidate);int match=!strcmp(candidate,key);gold_club_parent_key(shortname,candidate);match|=*shortname&&!strcmp(candidate,key);
   if(match){found=j;matches++;}
  }
  if(matches==1){parent[i]=found;removed++;}
 }

 int next=0;for(int i=0;i<n;i++)if(parent[i]==i)map[i]=next++;
 for(int i=0;i<n;i++)if(parent[i]!=i)map[i]=map[parent[i]];
 for(int i=n;i<n+nat;i++)map[i]=next+i-n;
 /* Hash only during offline preparation; normal identification reads the proof. */
 char path[1800];uint64_t bytes;
 snprintf(path,sizeof path,"%s/%s",dir,db.files[db.e[T_CLUB].file].name);if(!seasons_sha_file(path,&bytes,original_club))goto done;
 snprintf(path,sizeof path,"%s/%s",dir,db.files[db.e[T_STAFF].file].name);if(!seasons_sha_file(path,&bytes,original_staff))goto done;
 if(!removed){ok=subteam_origin(&db,dir,original_club,original_staff);snprintf(report,room,"Nessun club secondario da rimuovere.");goto done;}
 for(int i=0;i<count(&db,T_STAFF);i++){int c=gets32(row(&db,T_STAFF,i)+0x39);assigned[i]=c>=0&&c<n&&parent[c]!=c;}
 for(int t=T_CLUB;t<=T_NAT_CLUB;t++){
  for(int i=0;i<count(&db,t);i++){uint8_t *p=row(&db,t,i);subteam_ref(p,map,n+nat);for(int k=0xb3;k<=0xbb;k+=4)subteam_ref(p+k,map,n+nat);}touch(&db,t);
 }
 for(int i=0;i<count(&db,T_STAFF);i++){
  uint8_t *p=row(&db,T_STAFF,i);
  subteam_ref(p+0x24,map,n+nat);
  /* Players join the parent's squads. The parent's non-playing staff slots
   * still belong to its own staff, so displaced staff become unattached. */
  if(assigned[i] && p[95]!=2)put32(p+0x39,UINT32_MAX);
  else subteam_ref(p+0x39,map,n+nat);
  if(db.staff_size==STAFF_FILE_SIZE)for(int k=0;k<6;k++)subteam_ref(p+0x61+k*4,map,n+nat);
 }touch(&db,T_STAFF);
 for(int i=0;i<count(&db,T_PREFS);i++)for(int k=0;k<6;k++)subteam_ref(row(&db,T_PREFS,i)+4+k*4,map,n+nat);
 if(count(&db,T_PREFS))touch(&db,T_PREFS);
 for(int i=0;i<count(&db,T_HISTORY);i++)subteam_ref(row(&db,T_HISTORY,i)+10,map,n+nat);
 if(count(&db,T_HISTORY))touch(&db,T_HISTORY);
 for(int t=T_COMP_HISTORY;t<=T_NATION_HISTORY;t++){for(int i=0;i<count(&db,t);i++)for(int k=0;k<4;k++)subteam_ref(row(&db,t,i)+10+k*4,map,n+nat);if(count(&db,t))touch(&db,t);}
 DbEntry *club=&db.e[T_CLUB];DbFile *file=&db.files[club->file];int kept=0;
 for(int i=0;i<n;i++)if(parent[i]==i)memmove(row(&db,T_CLUB,kept++),row(&db,T_CLUB,i),CLUB_SIZE);
 size_t end=(size_t)club->off+(size_t)n*CLUB_SIZE,drop=(size_t)removed*CLUB_SIZE;
 memmove(file->data+end-drop,file->data+end,file->size-end);file->size-=drop;club->count=kept;
 for(int t=0;t<T_IDS;t++)if(t!=T_CLUB&&db.e[t].table>=0&&db.e[t].file==club->file&&db.e[t].off>club->off)db.e[t].off-=(int32_t)drop;
 /* Preserve any unrelated in-memory overlay while this explicit preparation runs. */
 uint8_t *saved_data[MAX_FILES],*saved_index=out_index;size_t saved_size[MAX_FILES],saved_index_size=out_index_size;
 for(int i=0;i<MAX_FILES;i++){saved_data[i]=out_data[i];saved_size[i]=out_size[i];out_data[i]=NULL;out_size[i]=0;}out_index=NULL;
 int built=rebuild(&db,log,sizeof log);char targets[MAX_FILES+2][1800],temps[MAX_FILES+2][1840],backups[MAX_FILES+2][1840];int count_files=0,backup_ready[MAX_FILES+2]={0};
 if(built){
  for(int i=0;i<db.nfiles;i++)if(out_data[i]){
   snprintf(targets[count_files],1800,"%s/%s",dir,db.files[i].name);snprintf(temps[count_files],1840,"%s.subteams.tmp",targets[count_files]);
   FILE *f=host_fopen(temps[count_files],"wb");int good=f&&fwrite(out_data[i],1,out_size[i],f)==out_size[i]&&!fflush(f)&&!host_sync(f);if(f&&fclose(f))good=0;if(!good){built=0;break;}count_files++;
  }
 }
 if(built){
  snprintf(targets[count_files],1800,"%s/%s",dir,db.index_name);snprintf(temps[count_files],1840,"%s.subteams.tmp",targets[count_files]);
  FILE *f=host_fopen(temps[count_files],"wb");built=f&&fwrite(out_index,1,out_index_size,f)==out_index_size&&!fflush(f)&&!host_sync(f);if(f&&fclose(f))built=0;if(built)count_files++;
 }
 /* All outputs and all backups must exist before replacing the first table. */
 for(int i=0;i<count_files&&built;i++){snprintf(backups[i],1840,"%s.subteams-rollback",targets[i]);built=subteam_copy(targets[i],backups[i]);backup_ready[i]=built;if(built){char original[1840];HostStat st;snprintf(original,sizeof original,"%s.before-subteams",targets[i]);if(host_stat(original,&st))built=subteam_copy(targets[i],original);}}
 int replaced=0;if(built)for(;replaced<count_files;replaced++)if(host_replace(temps[replaced],targets[replaced])){built=0;break;}
 if(!built)for(int i=0;i<replaced;i++)if(backup_ready[i])subteam_copy(backups[i],targets[i]);
 for(int i=0;i<count_files;i++)host_unlink(temps[i]);
 if(built){
  snprintf(path,sizeof path,"%s/gold-subteams-players.tsv",dir);FILE *f=host_fopen(path,"wb");built=f!=NULL;
  if(f){for(int i=0;i<count(&db,T_STAFF);i++)if(assigned[i]){
    uint8_t *p=row(&db,T_STAFF,i);int first=gets32(p+4),last=gets32(p+8);char a[61]="",b[61]="";
    if(first>=0&&first<count(&db,T_FIRST))field(row(&db,T_FIRST,first),51,a);
    if(last>=0&&last<count(&db,T_SECOND))field(row(&db,T_SECOND,last),51,b);
    if(fprintf(f,"%d\t%s\t%s\n",i,a,b)<0)built=0;
   }if(fflush(f)||host_sync(f))built=0;if(fclose(f))built=0;}
 }
 if(built){
  snprintf(path,sizeof path,"%s/gold-subteams-club-map.bin",dir);FILE *f=host_fopen(path,"wb");built=f!=NULL;
  if(f){uint8_t h[12];memcpy(h,"GLDSMAP1",8);put32(h+8,(uint32_t)(n+nat));built=fwrite(h,1,12,f)==12;
   for(int i=0;i<n+nat&&built;i++){uint8_t v[4];put32(v,(uint32_t)map[i]);built=fwrite(v,1,4,f)==4;}
   if(fflush(f)||host_sync(f))built=0;if(fclose(f))built=0;
  }
 }
 if(built)built=subteam_origin(&db,dir,original_club,original_staff);
 if(!built){for(int i=0;i<count_files;i++)if(backup_ready[i])subteam_copy(backups[i],targets[i]);snprintf(path,sizeof path,"%s/gold-subteams-origin",dir);host_unlink(path);}
 for(int i=0;i<MAX_FILES;i++){free(out_data[i]);out_data[i]=saved_data[i];out_size[i]=saved_size[i];}free(out_index);out_index=saved_index;out_index_size=saved_index_size;
 for(int i=0;i<count_files;i++)if(backup_ready[i])host_unlink(backups[i]);
 ok=built;if(ok)snprintf(report,room,"%d club secondari rimossi permanentemente; identita giocatori conservate.",removed);
 done:free(parent);free(map);free(assigned);db_free(&db);subteam_prepare_busy=0;
 if(!ok)snprintf(report,room,"Preparazione club secondari fallita; database precedente conservato.");return ok;
}

#ifndef GOLD_OFFLINE_SUBTEAMS
void season_records_assign_subteams(void)
{
 char folder[1300],path[1500];const char *selected=win_data_set_dir();if(selected&&*selected)snprintf(folder,sizeof folder,"%s",selected);else snprintf(folder,sizeof folder,"%s/Data",win_game_dir);
 snprintf(path,sizeof path,"%s/gold-subteams-players.tsv",folder);FILE *f=host_fopen(path,"rb");if(!f)return;
 uint32_t base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);char line[256];unsigned assigned=0;
 while(fgets(line,sizeof line,f)){
  char *a=strchr(line,'\t');if(!a)continue;*a++=0;char *b=strchr(a,'\t');if(!b)continue;*b++=0;b[strcspn(b,"\r\n")]=0;
  unsigned long id=strtoul(line,NULL,10);if(id>=n)continue;uint32_t person=base+(uint32_t)id*110,p=rd32(g_mem,person+0x61),club=rd32(g_mem,person+0x39),first=rd32(g_mem,person+4),last=rd32(g_mem,person+8);
  if(!p||g_mem[person+0x5f]!=2||!club||!last||strcmp(win_str(last),b)||(*a&&(!first||strcmp(win_str(first),a))))continue;
  int age=(int16_t)rd16(g_mem,person+0x18);unsigned team=youth_team_for_club(club,age);
  if(club_team_move(rd32(g_mem,club),(uint32_t)id,team,age))assigned++;
 }
 fclose(f);fprintf(stderr,"recomp: prepared subsidiary clubs: %u players assigned to parent squads\n",assigned);
}

/* A nonzero club selects the managed club for an explicit Assistant action. */
static unsigned assign_youth_by_age(uint32_t selected_club)
{
 uint32_t staff=rd32(g_mem,0xae23bcu),staff_count=rd32(g_mem,0xae2364u);
 uint32_t clubs=rd32(g_mem,0xae23b4u),club_count=rd32(g_mem,0xae235cu);
 if(!staff||!clubs)return 0;
 unsigned moved=0;
 for(uint32_t i=0;i<staff_count&&!rt_unwinding;i++){
  uint32_t person=staff+i*110u;
  int age=(int16_t)rd16(g_mem,person+0x18);
  if(!club_team_eligible(CLUB_U20,age)||!rd32(g_mem,person+0x61))continue;
  uint32_t club=rd32(g_mem,person+0x39);
  if((selected_club&&club!=selected_club)||club<clubs||(club-clubs)%581u||(club-clubs)/581u>=club_count)continue;
  unsigned team=youth_squad_for_club(club,age),existing;
  /* Dedicated academies assign their own age groups in academy_new_game(). */
  if(team<CLUB_U20||team>CLUB_U14)continue;
  uint32_t club_id=rd32(g_mem,club);
  if(club_team_assigned(club_id,i,&existing)&&existing==team)continue;
  if(selected_club){
   if(!club_team_move_guest(club,person,team))continue;
  }else if(!club_team_move(club_id,i,team,age))rt_fatal("cannot assign starting youth squad");
  moved++;
 }
 return moved;
}

void season_records_assign_starting_youth(void)
{
 fprintf(stderr,"recomp: starting youth squads: %u players assigned\n",assign_youth_by_age(0));
}

unsigned season_records_reassign_youth(uint32_t club)
{
 return club?assign_youth_by_age(club):0;
}

#endif
