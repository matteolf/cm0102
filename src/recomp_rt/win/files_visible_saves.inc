/* Remember only the physical file selected by the user. No recovery, copies
 * or migration of legacy overlays during reads or directory enumeration. */
static void remember_visible_save(const char *path)
{
 const char *base=strrchr(path,'/');base=base?base+1:path;
 if(!has_sav_ending(base)||!strcasecmp(base,"temp_save_file.sav"))return;
 if(!strcmp(actual_save_path,path))return;
 snprintf(actual_save_path,sizeof actual_save_path,"%s",path);
 fprintf(stderr,"recomp: physical saved-game file: %s\n",path);
}
