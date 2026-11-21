#include "player_import.h"
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv)
{
 char report[4096];int ok;
 if(argc==3&&!strcmp(argv[1],"--bundle"))ok=player_import_install_bundle(argv[2],report,sizeof report);
 else if(argc==2&&!strcmp(argv[1],"--consolidate"))ok=player_import_consolidate(report,sizeof report);
 else if(argc==2&&!strcmp(argv[1],"--prune"))ok=player_import_prune_obsolete(report,sizeof report);
 else if(argc==3&&!strcmp(argv[1],"--prune-bundle"))ok=player_import_prune_bundle(argv[2],report,sizeof report);
 else if(argc==2&&!strcmp(argv[1],"--prepare"))ok=player_import_prepare_catalog(report,sizeof report);
 else if(argc==3&&!strcmp(argv[1],"--csv"))ok=player_import_csv(argv[2],report,sizeof report);
 else if(argc==2&&!strcmp(argv[1],"--export"))ok=player_import_export_csv(report,sizeof report);
 else if(argc==2&&!strcmp(argv[1],"--history")){player_import_history(report,sizeof report);ok=1;}
 else ok=player_import_archives((const char *const *)(argv+1),(size_t)(argc-1),report,sizeof report);
 puts(report);
 if(ok){const char *path=player_import_pack_path();if(path)puts(path);}
 return ok?0:1;
}
