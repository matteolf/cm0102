#ifndef GOLD_STARTUP_WORKERS_H
#define GOLD_STARTUP_WORKERS_H

#include <stddef.h>
#include "options.h"

#ifdef _WIN32
#include <process.h>
#include <windows.h>
typedef HANDLE StartupWorkerHandle;
#else
#include <pthread.h>
#include <unistd.h>
typedef pthread_t StartupWorkerHandle;
#endif

/* Auto leaves one logical processor free on machines with at least three.
 * Explicit settings retain their original numeric values. */
static inline unsigned startup_worker_auto_limit(void)
{
    unsigned available = 0;
#ifdef _WIN32
    DWORD_PTR process = 0, system = 0;
    if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system)) {
        for (; process; process >>= 1) available += (unsigned)(process & 1);
    }
    if (!available) {
        SYSTEM_INFO info;
        GetSystemInfo(&info);
        available = (unsigned)info.dwNumberOfProcessors;
    }
#else
    long online = sysconf(_SC_NPROCESSORS_ONLN);
    if (online > 0) available = (unsigned)online;
#endif
    if (available < 1) return 1;
    if (available > 2) available--;
    return available > PLAYER_DATA_CPU_MAX ? PLAYER_DATA_CPU_MAX : available;
}

static inline unsigned startup_worker_limit(void)
{
    int option = options_enum(OPT_NEW_GAME_CPU);
    return option >= 0 && option < PLAYER_DATA_CPU_MAX ? (unsigned)option + 1 : startup_worker_auto_limit();
}

typedef struct {
    StartupWorkerHandle handle;
    void (*run)(void *);
    void *arg;
} StartupWorker;

#ifdef _WIN32
static unsigned __stdcall startup_worker_entry(void *arg)
#else
static void *startup_worker_entry(void *arg)
#endif
{
    StartupWorker *worker = arg;
    worker->run(worker->arg);
    return 0;
}

static inline int startup_worker_start(StartupWorker *worker, void (*run)(void *), void *arg)
{
    worker->run = run;
    worker->arg = arg;
#ifdef _WIN32
    worker->handle = (HANDLE)_beginthreadex(NULL, 0, startup_worker_entry, worker, 0, NULL);
    return worker->handle != NULL;
#else
    return pthread_create(&worker->handle, NULL, startup_worker_entry, worker) == 0;
#endif
}

static inline void startup_worker_join(StartupWorker *worker)
{
#ifdef _WIN32
    WaitForSingleObject(worker->handle, INFINITE);
    CloseHandle(worker->handle);
#else
    pthread_join(worker->handle, NULL);
#endif
}

/* Run ranges synchronously; the caller counts as one worker. Only use callbacks
 * with disjoint output and no access to the guest CPU, SDL, or mutable caches. */
typedef struct {
    void (*run)(void *, size_t, size_t);
    void *context;
    size_t first, end;
} WorkerRange;

static void startup_worker_range(void *arg)
{
    WorkerRange *range = arg;
    range->run(range->context, range->first, range->end);
}

static inline void startup_worker_ranges(unsigned workers, size_t count,
                                         void (*run)(void *, size_t, size_t), void *context)
{
    if (!count) return;
    if (workers < 2) { run(context, 0, count); return; }
    if (workers > PLAYER_DATA_CPU_MAX) workers = PLAYER_DATA_CPU_MAX;
    if (workers > count) workers = (unsigned)count;
    StartupWorker threads[PLAYER_DATA_CPU_MAX - 1];
    WorkerRange ranges[PLAYER_DATA_CPU_MAX];
    unsigned running = 0;
    size_t first = 0;
    for (unsigned i = 0; i < workers; i++) {
        size_t end = first + count / workers + (i < count % workers);
        ranges[i] = (WorkerRange){run, context, first, end};
        if (i + 1 == workers || !startup_worker_start(&threads[running], startup_worker_range, &ranges[i]))
            startup_worker_range(&ranges[i]);
        else running++;
        first = end;
    }
    for (unsigned i = 0; i < running; i++) startup_worker_join(&threads[i]);
}

#endif
