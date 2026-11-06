#ifndef CM0102_IMPORT_TEST_SDL_H
#define CM0102_IMPORT_TEST_SDL_H
/* The import-screen service test defers worker execution explicitly. */
typedef struct SDL_Thread SDL_Thread;
typedef struct { int value; } SDL_atomic_t;
SDL_Thread *SDL_CreateThread(int (*fn)(void *), const char *name, void *data);
void SDL_WaitThread(SDL_Thread *thread, int *status);
int SDL_AtomicSet(SDL_atomic_t *value, int n);
int SDL_AtomicGet(SDL_atomic_t *value);
const char *SDL_GetError(void);
#endif
