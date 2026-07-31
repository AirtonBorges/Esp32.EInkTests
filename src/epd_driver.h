#ifndef EPD_DRIVER_H
#define EPD_DRIVER_H

#include <lvgl.h>

void epd_driver_init();
void epd_flush_cb(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p);

#endif
