#ifndef THEME_CLEANER_UI_H
#define THEME_CLEANER_UI_H

#include <stdbool.h>

typedef enum { UI_CONFIRM, UI_CANCEL } ui_choice_t;

void        ui_sd_error(void);                     /* SD mount failed */
void        ui_nothing(const char *path);          /* nothing to clean */
void        ui_confirm(const char *path);          /* draw confirm prompt */
ui_choice_t ui_confirm_wait(void);                 /* POWER=confirm, VOL=cancel */
void        ui_deleting(const char *path);         /* progress screen */
void        ui_cancelled(void);                    /* user cancelled */
void        ui_result(bool ok, int fres, const char *path); /* outcome */
void        ui_reboot_wait(void);                  /* prompt+wait POWER; reboots */

#endif /* THEME_CLEANER_UI_H */
