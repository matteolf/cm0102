/* Shared Windows/POSIX logger. Included after each host implementation. */
#ifdef GOLD_DIAGNOSTIC_LOG
#undef fprintf
#include <stdarg.h>
static FILE *diagnostic_file;
void gold_log_close_file(void){if(diagnostic_file){fputs("\nrecomp: diagnostic log closed through normal cleanup\n",diagnostic_file);fclose(diagnostic_file);diagnostic_file=NULL;}}
int gold_log_open_file(const char *path)
{
    gold_log_close_file();HostStat st;
    if(!host_stat(path,&st)) {char previous[2048];snprintf(previous,sizeof previous,"%s.previous",path);host_replace(path,previous);}
    diagnostic_file=host_fopen(path,"wb");return diagnostic_file!=NULL;
}
static uint64_t diagnostic_origin;
static int diagnostic_started, diagnostic_line_start = 1;
uint64_t gold_log_time_us(void)
{
#ifdef _WIN32
    LARGE_INTEGER now, frequency;
    QueryPerformanceCounter(&now); QueryPerformanceFrequency(&frequency);
    return (uint64_t)(now.QuadPart / frequency.QuadPart) * 1000000u +
        (uint64_t)(now.QuadPart % frequency.QuadPart) * 1000000u / (uint64_t)frequency.QuadPart;
#else
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
#endif
}
int gold_log_fprintf(FILE *stream, const char *format, ...)
{
    va_list args, copy;
    va_start(args, format);
    if (stream != stderr) { int result = vfprintf(stream, format, args); va_end(args); return result; }
    char small[4096], *message = small;
    va_copy(copy, args); int length = vsnprintf(small, sizeof small, format, copy); va_end(copy);
    if (length < 0) { va_end(args); return length; }
    if ((size_t)length >= sizeof small) {
        message = malloc((size_t)length + 1);
        if (!message) { int result = vfprintf(stream, format, args); va_end(args); fflush(stream); return result; }
        vsnprintf(message, (size_t)length + 1, format, args);
    }
    va_end(args);
#ifdef _WIN32
    _lock_file(stream);
#else
    flockfile(stream);
#endif
    uint64_t tick = gold_log_time_us();
    if (!diagnostic_started) { diagnostic_origin = tick; diagnostic_started = 1; }
    size_t offset = 0;
    while (offset < (size_t)length) {
        if (diagnostic_line_start) {
            uint64_t wall = host_unix_time_us(); time_t seconds = (time_t)(wall / 1000000u); struct tm local = {0};
#ifdef _WIN32
            localtime_s(&local, &seconds);
#else
            localtime_r(&seconds, &local);
#endif
            char date[32]; strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", &local);
            char prefix[128];int n=snprintf(prefix,sizeof prefix,"[%s.%03u | total +%.3fs] ",date,(unsigned)(wall/1000u%1000u),
                tick>=diagnostic_origin?(double)(tick-diagnostic_origin)/1000000.0:0.0);
            fwrite(prefix,1,(size_t)n,stream);if(diagnostic_file)fwrite(prefix,1,(size_t)n,diagnostic_file);
            diagnostic_line_start = 0;
        }
        char *newline = memchr(message + offset, '\n', (size_t)length - offset);
        size_t bytes = newline ? (size_t)(newline - message) + 1 - offset : (size_t)length - offset;
        fwrite(message + offset, 1, bytes, stream); if(diagnostic_file)fwrite(message+offset,1,bytes,diagnostic_file);offset += bytes;
        if (newline) diagnostic_line_start = 1;
    }
    fflush(stream);if(diagnostic_file)fflush(diagnostic_file);
#ifdef _WIN32
    _unlock_file(stream);
#else
    funlockfile(stream);
#endif
    if (message != small) free(message);
    return length;
}
#endif
