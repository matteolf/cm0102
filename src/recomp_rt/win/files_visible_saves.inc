/* Explicit external .sav destinations belong to the user, not to the game's
 * protected installation overlay. Recover old overlays without overwriting a
 * different physical save. A tiny migration receipt prevents replaying an old
 * overlay after the visible copy has subsequently been saved. */
static int visible_copy(const char *source,const char *target)
{
 int in=host_open(source,O_RDONLY,0);if(in<0)return 0;
 int out=host_open(target,O_WRONLY|O_CREAT|O_EXCL,0644);if(out<0){host_close(in);return 0;}
 FILE *f=fdopen(out,"wb");if(!f){host_close(in);host_close(out);host_unlink(target);return 0;}
 char bytes[65536];long n;int ok=1;
 while((n=host_read(in,bytes,sizeof bytes))>0)if(fwrite(bytes,1,(size_t)n,f)!=(size_t)n){ok=0;break;}
 if(n<0)ok=0;host_close(in);if(fflush(f)||host_sync(f))ok=0;if(fclose(f))ok=0;
 if(!ok)host_unlink(target);return ok;
}
static int visible_equal(const char *a,const char *b)
{
 HostStat x,y;if(host_stat(a,&x)||host_stat(b,&y)||x.is_dir||y.is_dir||x.size!=y.size)return 0;
 int first=host_open(a,O_RDONLY,0),second=host_open(b,O_RDONLY,0),same=1;
 if(first<0||second<0){if(first>=0)host_close(first);if(second>=0)host_close(second);return 0;}
 char left[65536],right[65536];long n;
 while((n=host_read(first,left,sizeof left))>0)if(host_read(second,right,(uint32_t)n)!=n||memcmp(left,right,(size_t)n)){same=0;break;}
 if(n<0)same=0;host_close(first);host_close(second);return same;
}
static int visible_external_save(const char *physical,char *overlay,size_t room)
{
 const char *base=strrchr(physical,'/');if(!base||!base[1])return 0;base++;
 if(!strcasecmp(base,"temp_save_file.sav")||!exists(overlay))return (size_t)snprintf(overlay,room,"%s",physical)<room;
 char marker[2200],chosen[2048],name[512];snprintf(marker,sizeof marker,"%s.visible",overlay);
 FILE *map=host_fopen(marker,"rb");
 if(map){
  size_t n=fread(name,1,sizeof name-1,map);int good=!ferror(map)&&feof(map);fclose(map);name[n]=0;
  if(n&&name[n-1]=='\n')name[--n]=0;
  if(!good||!n||strchr(name,'/')||strchr(name,'\\')||strchr(name,':')||!has_sav_ending(name))return 0;
  /* A recovered conflict has its own visible filename. The original name
   * always opens the file actually shown under that name in Explorer. */
  return (size_t)snprintf(overlay,room,"%s",physical)<room;
 }
 if(errno!=ENOENT)return 0;
 snprintf(chosen,sizeof chosen,"%s",physical);
 if(exists(chosen)&&!visible_equal(overlay,chosen)){
  unsigned attempt;for(attempt=1;attempt<=1000;attempt++){
   if((size_t)snprintf(chosen,sizeof chosen,"%.*s-recuperato-%u.sav",(int)(strlen(physical)-4),physical,attempt)>=sizeof chosen)return 0;
   if(!exists(chosen)||visible_equal(overlay,chosen))break;
  }
  if(attempt>1000)return 0;
 }
 make_parents(chosen);
 if(!exists(chosen)&&!visible_copy(overlay,chosen)){
  fprintf(stderr,"recomp: cannot recover save %s -> %s: %s; original retained\n",overlay,chosen,strerror(errno));return 0;
 }
 const char *tail=strrchr(chosen,'/');if(!tail)return 0;tail++;
 char temporary[2300];snprintf(temporary,sizeof temporary,"%s.tmp-%llu",marker,(unsigned long long)host_unix_time_us());
 int fd=host_open(temporary,O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return 0;
 map=fdopen(fd,"wb");if(!map){host_close(fd);host_unlink(temporary);return 0;}
 int ok=fprintf(map,"%s\n",tail)>0;if(fflush(map)||host_sync(map))ok=0;if(fclose(map))ok=0;
 if(!ok||host_rename(temporary,marker)){host_unlink(temporary);return 0;}
 fprintf(stderr,"recomp: recovered visible save %s -> %s; original retained\n",overlay,chosen);
 return (size_t)snprintf(overlay,room,"%s",physical)<room;
}
static void remember_visible_save(const char *path)
{
 const char *base=strrchr(path,'/');base=base?base+1:path;
 if(!has_sav_ending(base)||!strcasecmp(base,"temp_save_file.sav"))return;
 if(!strcmp(actual_save_path,path))return;
 snprintf(actual_save_path,sizeof actual_save_path,"%s",path);
 fprintf(stderr,"recomp: physical saved-game file: %s\n",path);
}
static void recover_visible_folder(const char *physical,const char *overlay)
{
 if(in_game_dir(physical,strlen(win_game_dir))||!strcmp(physical,overlay))return;
 HostDir *d=host_opendir(overlay);if(!d)return;const char *name;
 while((name=host_readdir(d)))if(has_sav_ending(name)){
  char path[2048],legacy[2048];
  if((size_t)snprintf(path,sizeof path,"%s/%s",physical,name)>=sizeof path||(size_t)snprintf(legacy,sizeof legacy,"%s/%s",overlay,name)>=sizeof legacy)continue;
  if(visible_external_save(path,legacy,sizeof legacy))remember_visible_save(legacy);
 }
 host_closedir(d);
}
