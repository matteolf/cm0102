#include "player_import.h"
#include <stdio.h>
int main(int argc,char **argv)
{
 char report[1024];
 int ok=player_import_archives((const char *const *)(argv+1),(size_t)(argc-1),report,sizeof report);
 puts(report);
 if(ok){const char *path=player_import_pack_path();if(path)puts(path);}
 return ok?0:1;
}
