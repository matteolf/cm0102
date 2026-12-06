#ifndef GOLD_STARTUP_WORKERS_H
#define GOLD_STARTUP_WORKERS_H

#ifdef _WIN32
#include <process.h>
#include <windows.h>
typedef HANDLE StartupWorkerHandle;
#else
#include <pthread.h>
typedef pthread_t StartupWorkerHandle;
#endif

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

#endif
