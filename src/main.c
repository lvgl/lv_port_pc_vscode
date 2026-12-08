/**
 * @file main.c
 *
 * LVGL PC simulator.
 */

#include "lvgl/lvgl.h"
#include "hal.h"

#if HAS_UI
/* Header exported by the LVGL Editor into the ui/ folder */
#include "ui/ui.h"
#else
#include "lvgl/demos/lv_demos.h"
#endif

/* The LVGL Editor writes the UI's resolution into lv_conf.h */
#ifndef UI_HOR_RES
#define UI_HOR_RES 800
#endif
#ifndef UI_VER_RES
#define UI_VER_RES 480
#endif

#ifdef _WIN32
#include <windows.h>
static void msleep(uint32_t ms) { Sleep(ms); }
#else
#include <unistd.h>
static void msleep(uint32_t ms) { usleep(ms * 1000); }
#endif

int main(void)
{
    lv_init();

    /* Create the window and the input devices. Call it before lv_lock(): the
     * Win32 driver's window thread needs the lock while the window opens. */
    hal_init(UI_HOR_RES, UI_VER_RES);

    /* The Win32 driver runs its window on another thread, so build the UI
     * while holding the LVGL lock. Without an OS (SDL) this does nothing. */
    lv_lock();

#if HAS_UI
    /* Initialize the UI exported from the LVGL Pro Editor.
     * "A:ui" tells LVGL where the file-based assets (images, fonts) are,
     * relative to the working directory (the project root). */
    ui_init("A:ui");

    /* Load one of your screens, e.g.:
     *     lv_screen_load(home_create());
     */
#else
    /* No UI exported yet: run the widgets demo.
     * Export your UI from the LVGL Editor into ui/ to see it here. */
    lv_demo_widgets();
#endif

    lv_unlock();

    while(1) {
        uint32_t idle_ms = lv_timer_handler();
        if(idle_ms == LV_NO_TIMER_READY) idle_ms = LV_DEF_REFR_PERIOD;
        msleep(idle_ms);
    }

    return 0;
}
