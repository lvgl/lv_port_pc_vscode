/**
 * @file hal.c
 */

#include "hal.h"

#if LV_USE_WINDOWS

lv_display_t * hal_init(int32_t hor_res, int32_t ver_res)
{
    lv_display_t * disp = lv_windows_create_display(
                              L"LVGL Simulator", hor_res, ver_res,
                              100,    /*Zoom level: 100 = 100%*/
                              false,  /*allow_dpi_override*/
                              false); /*simulator_mode*/

    /* The window thread is running now, so take the lock only here */
    lv_lock();

    /* Keyboard and encoder-like input (Tab, arrows, Enter) navigate this group */
    lv_group_t * group = lv_group_create();
    lv_group_set_default(group);

    lv_windows_acquire_pointer_indev(disp);

    lv_indev_t * keypad = lv_windows_acquire_keypad_indev(disp);
    lv_indev_set_group(keypad, group);

    lv_indev_t * encoder = lv_windows_acquire_encoder_indev(disp);
    lv_indev_set_group(encoder, group);

    lv_unlock();

    return disp;
}

#elif LV_USE_SDL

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

#else
#error "Enable a display driver: LV_USE_SDL or LV_USE_WINDOWS (see configs/)"
#endif
