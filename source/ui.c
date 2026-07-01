#include <gfx/gfx.h>
#include <utils/btn.h>
#include <utils/util.h>
#include <utils/types.h>
#include "ui.h"

static void header(void)
{
    gfx_clear_grey(0x1B);
    gfx_con_setpos(0, 0);
    gfx_printf("theme-cleaner  --  Switch home-menu theme remover\n\n");
}

void ui_sd_error(void)
{
    header();
    gfx_printf("ERROR: could not mount the SD card.\n");
    gfx_printf("Nothing was changed.\n\n");
}

void ui_nothing(const char *path)
{
    header();
    gfx_printf("No home-menu theme override found:\n  %s\n\n", path);
    gfx_printf("Nothing to clean.\n\n");
}

void ui_confirm(const char *path)
{
    header();
    gfx_printf("A home-menu theme override was found:\n\n  %s\n\n", path);
    gfx_printf("This will PERMANENTLY DELETE that folder and everything\n");
    gfx_printf("inside it, restoring the stock home menu.\n\n");
    gfx_printf("  POWER    = delete it now\n");
    gfx_printf("  VOL +/-  = cancel, change nothing\n");
}

ui_choice_t ui_confirm_wait(void)
{
    msleep(500);                 /* let the launch keypress settle */
    for (;;) {
        u32 btn = btn_wait();
        if (btn & BTN_POWER)
            return UI_CONFIRM;
        if (btn & (BTN_VOL_UP | BTN_VOL_DOWN))
            return UI_CANCEL;
    }
}

void ui_deleting(const char *path)
{
    header();
    gfx_printf("Deleting:\n  %s\n\nPlease wait...\n", path);
}

void ui_cancelled(void)
{
    header();
    gfx_printf("Cancelled. Nothing was deleted.\n\n");
}

void ui_result(bool ok, int fres, const char *path)
{
    header();
    if (ok) {
        gfx_printf("Success!\n\nRemoved:\n  %s\n\n", path);
        gfx_printf("Reboot and the stock home menu should load.\n\n");
    } else {
        gfx_printf("FAILED (FatFS error %d).\n\n", fres);
        gfx_printf("Some files under:\n  %s\nmay remain.\n\n", path);
    }
}

void ui_reboot_wait(void)
{
    gfx_printf("Press POWER to reboot.\n");
    msleep(500);
    for (;;) {
        u32 btn = btn_wait();
        if (btn & BTN_POWER)
            power_set_state(POWER_OFF_REBOOT);
    }
}
