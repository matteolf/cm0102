/* Persistent recognition covers installed Data as well as unpacked databases.
 * Count real SHA file reads, then discard process state to exercise disk hits. */
#include "seasons_zip.h"
#include "../../src/recomp_rt/host.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utime.h>

static int hash_reads;
static int counted_sha(const char *, uint64_t *, char [65]);
#define seasons_sha_file counted_sha
#include "../../src/recomp_rt/win/seasons_db.c"
#undef seasons_sha_file

char win_game_dir[1024];
static char save_root[1024];
const char *win_databases_root(void) { return save_root; }
static char club_sha[65], staff_sha[65];
const SeasonKnownDb seasons_known_dbs[] = {
    {"Test database", "ODB", 2001, SEASONS_ROLE_OFFICIAL_BASE, 3, 4, club_sha, staff_sha}
};
const int seasons_known_count = 1;

static int counted_sha(const char *path, uint64_t *size, char hex[65])
{
    hash_reads++;
    return seasons_sha_file(path, size, hex);
}

static void forget_process(void)
{
    memset(cache, 0, sizeof cache);
    cache_used = cache_next = 0;
    cache_loaded[0] = 0;
    hash_reads = 0;
}

static void write_old(const char *path, const char *text, int seconds)
{
    FILE *f = host_fopen(path, "wb");
    assert(f);
    assert(fwrite(text, 1, strlen(text), f) == strlen(text));
    assert(!fclose(f));
    struct utimbuf t = {time(NULL) - seconds, time(NULL) - seconds};
    assert(!utime(path, &t));
}

int main(void)
{
    char temp[] = "/tmp/cm0102-identify-cache-XXXXXX";
    assert(mkdtemp(temp));
    char data[1200], club[1300], staff[1300], cachedir[1200], cachefile[1300];
    snprintf(win_game_dir, sizeof win_game_dir, "%s/game", temp);
    snprintf(save_root, sizeof save_root, "%s/user", temp);
    snprintf(data, sizeof data, "%s/Data", win_game_dir);
    snprintf(club, sizeof club, "%s/club.dat", data);
    snprintf(staff, sizeof staff, "%s/staff.dat", data);
    snprintf(cachedir, sizeof cachedir, "%s/Databases", save_root);
    snprintf(cachefile, sizeof cachefile, "%s/.identify-cache", cachedir);
    assert(!host_mkdir(win_game_dir));
    assert(!host_mkdir(save_root));
    assert(!host_mkdir(data));
    write_old(club, "AAA", 120);
    write_old(staff, "BBBB", 120);
    uint64_t size;
    assert(seasons_sha_file(club, &size, club_sha));
    assert(seasons_sha_file(staff, &size, staff_sha));

    assert(seasons_db_identify(data) == seasons_known_dbs && hash_reads == 2);
    HostStat st;
    assert(!host_stat(cachefile, &st));
    /* Neither a cache nor a temporary file is written in the installation. */
    HostDir *dir = host_opendir(data);
    const char *entry;
    int files = 0;
    while ((entry = host_readdir(dir))) if (strcmp(entry, ".") && strcmp(entry, "..")) files++;
    host_closedir(dir);
    assert(files == 2);

    forget_process();
    assert(seasons_db_identify(data) == seasons_known_dbs && hash_reads == 0);
    write_old(staff, "BBBB", 100); /* same bytes, different timestamp */
    forget_process();
    assert(seasons_db_identify(data) == seasons_known_dbs && hash_reads == 2);
    write_old(staff, "BBBC", 90); /* edited database, same size */
    forget_process();
    assert(!seasons_db_identify(data) && hash_reads == 2);
    forget_process();
    assert(!seasons_db_identify(data) && hash_reads == 0); /* unknown is cached too */

    write_old(staff, "BBBB", 80);
    forget_process();
    assert(seasons_db_identify(data) == seasons_known_dbs && hash_reads == 2);
    FILE *f = host_fopen(cachefile, "r+b");
    assert(f);
    char header[64];
    assert(fgets(header, sizeof header, f));
    long row = ftell(f);
    assert(fseek(f, row + 1, SEEK_SET) == 0 && fputc('X', f) != EOF && !fclose(f));
    forget_process();
    assert(seasons_db_identify(data) == seasons_known_dbs && hash_reads == 2); /* corrupt row */

    staff_sha[0] = staff_sha[0] == '0' ? '1' : '0'; /* updated signatures table */
    forget_process();
    assert(!seasons_db_identify(data) && hash_reads == 2);
    assert(seasons_sha_file(staff, &size, staff_sha));
    forget_process();
    char report[200];
    assert(seasons_db_preflight(report, sizeof report) == 1 && hash_reads == 2);
    assert(strstr(report, "1 (1 "));
    forget_process();
    assert(seasons_db_preflight(report, sizeof report) == 1 && hash_reads == 0);
    assert(!host_unlink(staff));
    forget_process();
    assert(!seasons_db_identify(data) && hash_reads == 0);

    assert(!host_unlink(club));
    assert(!host_unlink(cachefile));
    assert(!host_rmdir(cachedir));
    assert(!host_rmdir(data));
    assert(!host_rmdir(win_game_dir));
    assert(!host_rmdir(save_root));
    assert(!host_rmdir(temp));
    puts("persistent database fingerprint cache: passed");
    return 0;
}
