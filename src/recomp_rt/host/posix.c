/* The host functions of host.h on macOS and Linux (POSIX). */
#include "../host.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <spawn.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#else
#include <sys/resource.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

void *host_reserve(size_t size)
{
    void *m = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    return m == MAP_FAILED ? NULL : m;
}

int host_open(const char *path, int flags, int mode) { return open(path, flags, mode); }
long host_read(int fd, void *buf, uint32_t n) { return (long)read(fd, buf, n); }
long host_write(int fd, const void *buf, uint32_t n) { return (long)write(fd, buf, n); }
int64_t host_seek(int fd, int64_t off, int whence) { return (int64_t)lseek(fd, (off_t)off, whence); }
int host_truncate(int fd, int64_t size) { return ftruncate(fd, (off_t)size); }
int host_close(int fd) { return close(fd); }

int host_stat(const char *path, HostStat *out)
{
    struct stat st;
    if (stat(path, &st)) return -1;
    out->is_dir = S_ISDIR(st.st_mode);
    out->size = (uint64_t)st.st_size;
    out->mtime = (int64_t)st.st_mtime;
    return 0;
}

int host_mkdir(const char *path) { return mkdir(path, 0755); }
int host_unlink(const char *path) { return unlink(path); }
int host_rmdir(const char *path) { return rmdir(path); }
int host_rename(const char *from, const char *to) { return rename(from, to); }
int host_replace(const char *from, const char *to) { return rename(from, to); }
int host_sync(FILE *f) { return fsync(fileno(f)); }

HostDir *host_opendir(const char *path) { return (HostDir *)opendir(path); }

const char *host_readdir(HostDir *d)
{
    struct dirent *e = readdir((DIR *)d);
    return e ? e->d_name : NULL;
}

void host_closedir(HostDir *d) { closedir((DIR *)d); }

int host_realpath(const char *path, char *out, size_t room)
{
    char buf[PATH_MAX];
    if (!realpath(path, buf)) return 0;
    return (size_t)snprintf(out, room, "%s", buf) < room;
}

int host_program_path(char *out, size_t room)
{
    char exe[PATH_MAX];
#ifdef __APPLE__
    uint32_t n = sizeof exe;
    if (_NSGetExecutablePath(exe, &n)) return 0;
#else
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    if (n <= 0) return 0;
    exe[n] = 0;
#endif
    return host_realpath(exe, out, room);
}

int host_current_dir(char *out, size_t room) { return getcwd(out, room) != NULL; }

int host_user_dir(char *out, size_t room)
{
    const char *home = getenv("HOME");
    if (!home || !*home) {
        fprintf(stderr, "cm0102_recomp: HOME is not set, so the user folder is unknown.\n");
        return 0;
    }
#ifdef __APPLE__
    return (size_t)snprintf(out, room, "%s/Library/Application Support/cm0102", home) < room;
#else
    const char *xdg = getenv("XDG_DATA_HOME");
    if (xdg && *xdg) return (size_t)snprintf(out, room, "%s/cm0102", xdg) < room;
    return (size_t)snprintf(out, room, "%s/.local/share/cm0102", home) < room;
#endif
}

int host_home_dir(char *out, size_t room)
{
    const char *home = getenv("HOME");
    return home && *home && (size_t)snprintf(out, room, "%s", home) < room;
}

char host_cd_drive(void) { return 'D'; }
int host_has_drive(char letter) { (void)letter; return 0; }

void host_gmtime(time_t t, struct tm *out) { gmtime_r(&t, out); }
void host_localtime(time_t t, struct tm *out) { localtime_r(&t, out); }

int32_t host_bias_minutes(void)
{
    time_t now = time(NULL);
    struct tm t;
    localtime_r(&now, &t);
    return (int32_t)(-t.tm_gmtoff / 60);
}

uint64_t host_unix_time_us(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000u + (uint64_t)tv.tv_usec;
}

FILE *host_fopen(const char *utf8_path, const char *mode)
{
    return fopen(utf8_path, mode);
}

#ifdef __linux__
/* The game makes a host call for every call of the original, so it needs a deep stack (the Mac build
 * asks the linker for 256 MB). On Linux the stack limit is set before the program starts: raise it,
 * then start the program again. RECOMP_STACK_SET stops a second start. */
__attribute__((constructor)) static void raise_stack(void)
{
    const rlim_t want = 0x10000000;
    struct rlimit r;
    if (getenv("RECOMP_STACK_SET") || getrlimit(RLIMIT_STACK, &r)) return;
    if (r.rlim_cur == RLIM_INFINITY || r.rlim_cur >= want) return;
    if (r.rlim_max != RLIM_INFINITY && r.rlim_max < want) r.rlim_cur = r.rlim_max;
    else r.rlim_cur = want;
    if (setrlimit(RLIMIT_STACK, &r)) return;
    setenv("RECOMP_STACK_SET", "1", 1);
    extern char **environ;
    /* Keep the arguments: read them from /proc/self/cmdline. */
    static char buf[16384];
    int fd = open("/proc/self/cmdline", O_RDONLY);
    if (fd < 0) return;
    ssize_t n = read(fd, buf, sizeof buf - 1);
    close(fd);
    if (n <= 0) return;
    buf[n] = 0;
    char *args[256];
    int k = 0;
    for (char *p = buf; p < buf + n && k < 255; p += strlen(p) + 1) args[k++] = p;
    args[k] = NULL;
    execve("/proc/self/exe", args, environ);
}
#endif

/* The display report (host.h). */
#include <sys/utsname.h>
#ifdef __APPLE__
#include <sys/sysctl.h>
static void sysctl_text(const char *name, char *out, size_t room)
{
    size_t n = room;
    if (sysctlbyname(name, out, &n, NULL, 0) || !n) snprintf(out, room, "?");
}
#endif

void host_system_name(char *out, size_t room)
{
    struct utsname u;
    if (uname(&u)) memset(&u, 0, sizeof u);
#ifdef __APPLE__
    char version[64], model[64];
    sysctl_text("kern.osproductversion", version, sizeof version);
    sysctl_text("hw.model", model, sizeof model);
    int translated = 0;
    size_t n = sizeof translated;
    if (sysctlbyname("sysctl.proc_translated", &translated, &n, NULL, 0)) translated = 0;
    snprintf(out, room, "macOS %s, %s, %s%s\n", version, model, u.machine,
             translated ? " (the game runs under Rosetta)" : "");
#else
    char name[256] = "";
    FILE *f = fopen("/etc/os-release", "r");
    char line[256];
    while (f && fgets(line, sizeof line, f)) {
        if (strncmp(line, "PRETTY_NAME=", 12)) continue;
        char *v = line + 12;
        if (*v == '"') v++;
        v[strcspn(v, "\"\n")] = 0;
        snprintf(name, sizeof name, "%s", v);
    }
    if (f) fclose(f);
    snprintf(out, room, "%.200s, %s %s, %s\n", name[0] ? name : "Linux", u.sysname, u.release, u.machine);
#endif
}

void host_display_notes(char *out, size_t room)
{
    out[0] = 0;
#ifndef __APPLE__
    static const char *const names[] = {"XDG_SESSION_TYPE", "XDG_CURRENT_DESKTOP", "WAYLAND_DISPLAY", "DISPLAY",
                                        "GDK_SCALE", "GDK_DPI_SCALE", "QT_SCALE_FACTOR", "SDL_VIDEODRIVER",
                                        "SteamDeck"};
    size_t len = 0;
    for (size_t i = 0; i < sizeof names / sizeof *names && len < room; i++) {
        const char *v = getenv(names[i]);
        len += (size_t)snprintf(out + len, room - len, "%s: %s\n", names[i], v && *v ? v : "(not set)");
    }
    if (len < room)
        snprintf(out + len, room - len, "AppImage: %s\n", getenv("APPIMAGE") ? "yes" : "no");
#endif
}

/* The folder picker: AppleScript's choose folder on a Mac, zenity or kdialog on Linux. Their answer is the
 * path on one line; a cancel gives no line. */
int host_pick_folder(const char *title, char *out, size_t room)
{
    char cmd[512];
#ifdef __APPLE__
    snprintf(cmd, sizeof cmd, "osascript -e 'POSIX path of (choose folder with prompt \"%s\")' 2>/dev/null", title);
#else
    if (!system("command -v zenity >/dev/null 2>&1"))
        snprintf(cmd, sizeof cmd, "zenity --file-selection --directory --title='%s' 2>/dev/null", title);
    else if (!system("command -v kdialog >/dev/null 2>&1"))
        snprintf(cmd, sizeof cmd, "kdialog --getexistingdirectory ~ --title '%s' 2>/dev/null", title);
    else
        return -1;
#endif
    FILE *f = popen(cmd, "r");
    if (!f) return -1;
    char line[2048] = "";
    char *got = fgets(line, sizeof line, f);
    pclose(f);
    if (!got) return 0;
    size_t n = strcspn(line, "\r\n");
    line[n] = 0;
    while (n > 1 && line[n - 1] == '/') line[--n] = 0;
    if (!n || n >= room) return 0;
    memcpy(out, line, n + 1);
    return 1;
}

void host_free_paths(char **paths, size_t count)
{
    for (size_t i = 0; i < count; i++) free(paths[i]);
    free(paths);
}

/* The picker receives its title as an argument, never as shell text. Its
 * newline-separated output preserves spaces, quotes and UTF-8 characters. */
static int pick_zip_program(char *const argv[], char ***paths, size_t *count)
{
    enum { MAX_SELECTION = 1024, MAX_OUTPUT = 4 * 1024 * 1024 };
    int pipefd[2];
    if (pipe(pipefd)) return -1;
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions)) { close(pipefd[0]); close(pipefd[1]); return -1; }
    int error = posix_spawn_file_actions_adddup2(&actions, pipefd[1], STDOUT_FILENO);
    if (!error) error = posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
    if (!error) error = posix_spawn_file_actions_addclose(&actions, pipefd[0]);
    if (!error) error = posix_spawn_file_actions_addclose(&actions, pipefd[1]);
    pid_t child = 0;
    extern char **environ;
    if (!error) error = posix_spawnp(&child, argv[0], &actions, NULL, argv, environ);
    posix_spawn_file_actions_destroy(&actions);
    close(pipefd[1]);
    if (error) { close(pipefd[0]); return error == ENOENT ? -2 : -1; }
    char **chosen = calloc(MAX_SELECTION, sizeof *chosen);
    size_t used = 0, fill = 0, total = 0;
    char line[PATH_MAX], chunk[4096];
    int failed = chosen == NULL;
    for (;;) {
        ssize_t n = read(pipefd[0], chunk, sizeof chunk);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) failed = 1;
        if (n <= 0) break;
        total += (size_t)n;
        if (total > MAX_OUTPUT) failed = 1;
        for (ssize_t i = 0; i < n && !failed; i++) {
            if (chunk[i] == '\n') {
                if (!fill) continue;
                if (used == MAX_SELECTION || !(chosen[used] = malloc(fill + 1))) { failed = 1; break; }
                memcpy(chosen[used], line, fill); chosen[used++][fill] = 0; fill = 0;
            } else if (!chunk[i] || fill + 1 == sizeof line) failed = 1;
            else line[fill++] = chunk[i];
        }
    }
    close(pipefd[0]);
    int status;
    while (waitpid(child, &status, 0) < 0) if (errno != EINTR) { failed = 1; status = 0; break; }
    if (!failed && fill) {
        if (used == MAX_SELECTION || !(chosen[used] = malloc(fill + 1))) failed = 1;
        else { memcpy(chosen[used], line, fill); chosen[used++][fill] = 0; }
    }
    if (failed || !WIFEXITED(status) || WEXITSTATUS(status)) {
        host_free_paths(chosen, used);
        if (failed || !WIFEXITED(status)) return -1;
        return WEXITSTATUS(status) == 127 ? -2 : WEXITSTATUS(status) == 1 ? 0 : -1;
    }
    if (!used) { host_free_paths(chosen, used); return 0; }
    *paths = chosen; *count = used;
    return 1;
}

int host_pick_zip_files(const char *title, char ***paths, size_t *count)
{
    *paths = NULL; *count = 0;
#ifdef __APPLE__
    static const char script[] =
        "on run argv\n"
        "set picked to choose file with prompt (item 1 of argv) of type {\"public.zip-archive\"} with multiple selections allowed\n"
        "set answer to \"\"\n"
        "repeat with pickedFile in picked\n"
        "set answer to answer & (POSIX path of pickedFile) & linefeed\n"
        "end repeat\nreturn answer\nend run";
    char *argv[] = {"osascript", "-e", (char *)script, (char *)title, NULL};
    int result = pick_zip_program(argv, paths, count);
#else
    char *zenity[] = {"zenity", "--file-selection", "--multiple", "--separator=\n",
                      "--file-filter=Database ZIP | *.zip *.ZIP", "--title", (char *)title, NULL};
    int result = pick_zip_program(zenity, paths, count);
    if (result == -2) {
        char *kdialog[] = {"kdialog", "--getopenfilename", ".", "*.zip *.ZIP|Database ZIP",
                           "--multiple", "--separate-output", "--title", (char *)title, NULL};
        result = pick_zip_program(kdialog, paths, count);
    }
#endif
    return result == -2 ? -1 : result;
}

int host_pick_csv_file(const char *title,char ***paths,size_t *count)
{
 *paths=NULL;*count=0;
#ifdef __APPLE__
 char *argv[]={"osascript","-e","on run argv\nset picked to choose file with prompt (item 1 of argv) of type {\"public.comma-separated-values-text\"}\nreturn POSIX path of picked\nend run",(char *)title,NULL};
 int result=pick_zip_program(argv,paths,count);
#else
 char *argv[]={"zenity","--file-selection","--file-filter=CSV | *.csv *.CSV","--title",(char *)title,NULL};
 int result=pick_zip_program(argv,paths,count);
 if(result==-2){char *fallback[]={"kdialog","--getopenfilename",".","*.csv *.CSV|CSV","--title",(char *)title,NULL};result=pick_zip_program(fallback,paths,count);}
#endif
 return result==-2?-1:result;
}

/* Open folder: "open <folder>" on a Mac, "xdg-open <folder>" on Linux, started with posix_spawn and its own
 * argument list, so a path with spaces or quotes needs no shell. The program is looked up on PATH first, so a
 * computer without it gives 0: posix_spawnp does not report a program it cannot run on every system (glibc in the
 * amd64 container of the Linux tests starts a child that exits with 127). The program is not waited for: xdg-open may run as long as the file manager. Each call collects the programs of
 * earlier calls that have ended. In an AppImage, the AppImage's own library folder leaves LD_LIBRARY_PATH (AppRun
 * puts it first), so the file manager uses the libraries of the system. */
extern char **environ;

static char **open_folder_env(void)
{
    const char *appdir = getenv("APPDIR"), *paths = getenv("LD_LIBRARY_PATH");
    if (!appdir || !*appdir || !paths) return environ;
    static char line[4096];
    size_t al = strlen(appdir), len = (size_t)snprintf(line, sizeof line, "LD_LIBRARY_PATH=");
    for (const char *p = paths; *p;) {
        size_t n = strcspn(p, ":");
        if (n && strncmp(p, appdir, al) && len + n + 2 < sizeof line) {
            if (line[len - 1] != '=') line[len++] = ':';
            memcpy(line + len, p, n);
            len += n;
            line[len] = 0;
        }
        p += n + (p[n] == ':');
    }
    static char *env[1024];
    size_t k = 0;
    for (char **e = environ; *e && k + 2 < sizeof env / sizeof *env; e++)
        if (strncmp(*e, "LD_LIBRARY_PATH=", 16)) env[k++] = *e;
    env[k++] = line;
    env[k] = NULL;
    return env;
}

/* The path of a program that can run: name itself when it has a "/", else the first match on PATH. 0 when none. */
static int find_program(const char *name, char *out, size_t room)
{
    if (strchr(name, '/')) {
        snprintf(out, room, "%s", name);
        return !access(out, X_OK);
    }
    const char *paths = getenv("PATH");
    for (const char *p = paths ? paths : "/usr/bin:/bin"; *p;) {
        size_t n = strcspn(p, ":");
        if (n && (size_t)snprintf(out, room, "%.*s/%s", (int)n, p, name) < room && !access(out, X_OK)) return 1;
        p += n + (p[n] == ':');
    }
    return 0;
}

int host_open_folder(const char *path)
{
    static pid_t started[16];
    for (int i = 0; i < 16; i++)
        if (started[i] > 0 && waitpid(started[i], NULL, WNOHANG) != 0) started[i] = 0;
    struct stat st;
    if (stat(path, &st) || !S_ISDIR(st.st_mode)) return 0;
    const char *program = getenv("RECOMP_OPEN_FOLDER_PROGRAM");
#ifdef __APPLE__
    if (!program || !*program) program = "open";
#else
    if (!program || !*program) program = "xdg-open";
#endif
    char full[PATH_MAX];
    if (!find_program(program, full, sizeof full)) return 0;
    char *argv[3] = {(char *)program, (char *)path, NULL};
    pid_t pid;
    if (posix_spawn(&pid, full, NULL, NULL, argv, open_folder_env())) return 0;
    for (int i = 0; i < 16; i++)
        if (started[i] <= 0) {
            started[i] = pid;
            break;
        }
    return 1;
}


#include "diagnostics.inc"

void host_debug_console(int enabled) { (void)enabled; }

/* NTFS compression is optional; other hosts keep ordinary files. */
int host_compress_file(const char *path,uint64_t *before,uint64_t *after)
{(void)path;if(before)*before=0;if(after)*after=0;return 0;}

/* The offline Windows helper is not shipped on POSIX platforms. */
int host_run_player_preparer(const char *program,const char *base_dir)
{(void)program;(void)base_dir;return -1;}
