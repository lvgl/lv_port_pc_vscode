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

    /* Create the SDL window and the input devices */
    hal_init(800, 480);

#if HAS_UI
    /* Initialize the UI exported from the LVGL Editor.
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

    while(1) {
        uint32_t idle_ms = lv_timer_handler();
        if(idle_ms == LV_NO_TIMER_READY) idle_ms = LV_DEF_REFR_PERIOD;
        msleep(idle_ms);
    }

    return 0;
}
