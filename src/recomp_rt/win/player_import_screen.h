#ifndef CM0102_PLAYER_IMPORT_SCREEN_H
#define CM0102_PLAYER_IMPORT_SCREEN_H
/* Start screen only. Importing never mutates an open career. */
void player_import_screen_open(void);
int player_import_screen_sync_if_needed(void);
#endif
