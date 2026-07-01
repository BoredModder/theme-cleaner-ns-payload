#ifndef THEME_CLEANER_CONFIG_H
#define THEME_CLEANER_CONFIG_H

/* Single source of truth for the folder to remove.
 * 0100000000001000 is the qlaunch (home menu) title ID; its LayeredFS
 * override lives here. Deleting it restores the stock home menu. */
#define THEME_PATH "sd:/atmosphere/contents/0100000000001000"

/* Guard against pathological/deep trees blowing the stack. */
#define THEME_CLEANER_MAX_DEPTH 64

#endif /* THEME_CLEANER_CONFIG_H */
