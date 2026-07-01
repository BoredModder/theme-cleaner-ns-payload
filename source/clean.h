#ifndef THEME_CLEANER_CLEAN_H
#define THEME_CLEANER_CLEAN_H

#include <stdbool.h>

/* True if THEME_PATH currently exists on the SD card. */
bool theme_exists(void);

/* Recursively delete THEME_PATH and everything under it.
 * Returns FR_OK (0) on success, otherwise the failing FatFS result code.
 * Leaves are removed before their parents; on any error it stops and
 * returns that error (partial deletion may have occurred). */
int theme_delete_recursive(void);

#endif /* THEME_CLEANER_CLEAN_H */
