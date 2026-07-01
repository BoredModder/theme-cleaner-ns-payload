// source/main.c — theme-cleaner entry point and state machine
#include <soc/hw_init.h>
#include <mem/heap.h>
#include <mem/minerva.h>
#include <soc/bpmp.h>
#include <display/di.h>
#include <gfx/gfx.h>
#include <utils/util.h>
#include <utils/types.h>
#include <libs/fatfs/ff.h>
#include "nx_sd.h"

#include "config.h"
#include "clean.h"
#include "ui.h"

extern void pivot_stack(u32 stack_top);

static void hardware_init(void)
{
    hw_init();
    pivot_stack(IPL_STACK_TOP);
    heap_init(IPL_HEAP_START);

    minerva_init();
    minerva_change_freq(FREQ_800);

    display_init();
    u32 *fb = display_init_framebuffer_pitch();
    gfx_init_ctxt(fb, 720, 1280, 720);
    gfx_con_init();
    display_backlight_pwm_init();
    display_backlight_brightness(100, 1000);

    bpmp_clk_rate_set(BPMP_CLK_DEFAULT_BOOST);
}

void ipl_main(void)
{
    hardware_init();

    /* Init: mount SD */
    if (!sd_mount()) {
        ui_sd_error();
        ui_reboot_wait();           /* never returns */
    }

    /* Scan */
    if (!theme_exists()) {
        ui_nothing(THEME_PATH);
        ui_reboot_wait();
    }

    /* Confirm */
    ui_confirm(THEME_PATH);
    if (ui_confirm_wait() == UI_CANCEL) {
        ui_cancelled();
        ui_reboot_wait();
    }

    /* Delete */
    ui_deleting(THEME_PATH);
    int res = theme_delete_recursive();

    /* End */
    ui_result(res == FR_OK, res, THEME_PATH);
    ui_reboot_wait();
}
