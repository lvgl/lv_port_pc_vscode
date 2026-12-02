/**
 * @file hal.c
 */

#include "hal.h"

lv_display_t * hal_init(int32_t hor_res, int32_t ver_res)
{
    lv_display_t * disp = lv_sdl_window_create(hor_res, ver_res);

    /* Keyboard and encoder-like input (Tab, arrows, Enter) navigate this group */
    lv_group_t * group = lv_group_create();
    lv_group_set_default(group);

    lv_sdl_mouse_create();

    lv_indev_t * mousewheel = lv_sdl_mousewheel_create();
    lv_indev_set_group(mousewheel, group);

    lv_indev_t * keyboard = lv_sdl_keyboard_create();
    lv_indev_set_group(keyboard, group);

    return disp;
}
