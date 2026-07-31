#include <Arduino.h>
#include <lvgl.h>
#include "epd_driver.h"
#include "ui/ui.h"
#include "ui/screens.h"

#define DISP_BUF_SIZE (200 * 25)

static uint8_t buf[DISP_BUF_SIZE];

static lv_disp_drv_t disp_drv;
static lv_disp_draw_buf_t draw_buf;

static void btn_event_cb(lv_event_t *e) {
  lv_obj_t *label = (lv_obj_t *)lv_event_get_user_data(e);
  static int count = 0;
  count++;
  lv_label_set_text_fmt(label, "Count: %d", count);
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n=== LVGL ePaper Demo ===");

  epd_driver_init();
  Serial.println("EPD initialized");

  lv_init();
  Serial.println("LVGL initialized");

  lv_disp_draw_buf_init(&draw_buf, buf, NULL, DISP_BUF_SIZE);
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = 200;
  disp_drv.ver_res = 200;
  disp_drv.draw_buf = &draw_buf;
  disp_drv.flush_cb = epd_flush_cb;
  disp_drv.full_refresh = 1;
  lv_disp_drv_register(&disp_drv);
  Serial.println("Display created");

  ui_init();

  // EEZ's lv_scr_load path is a no-op on this LVGL build; force active screen.
  // Keep this in main.cpp so EEZ re-exports of screens.c don't wipe it.
  lv_disp_t *disp = lv_disp_get_default();
  lv_theme_apply(objects.main);
  lv_obj_set_style_pad_all(objects.main, 0, 0);
  lv_obj_set_style_border_width(objects.main, 0, 0);
  lv_obj_set_style_bg_color(objects.main, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(objects.main, LV_OPA_COVER, 0);

  lv_obj_t *label = NULL;
  lv_obj_t *img = NULL;
  for (uint32_t i = 0; i < lv_obj_get_child_cnt(objects.main); i++) {
    lv_obj_t *child = lv_obj_get_child(objects.main, i);
    if (lv_obj_check_type(child, &lv_label_class)) {
      label = child;
      lv_obj_set_style_text_color(child, lv_color_black(), 0);
      lv_obj_set_style_text_align(child, LV_TEXT_ALIGN_CENTER, 0);
    } else if (lv_obj_check_type(child, &lv_img_class)) {
      img = child;
      // ALPHA_1BIT uses recolor as ink color; keep opa moderate so alpha still matters
      lv_obj_set_style_img_recolor(child, lv_color_black(), 0);
      lv_obj_set_style_img_recolor_opa(child, LV_OPA_TRANSP, 0);
      const void *src = lv_img_get_src(child);
      if (src) {
        const lv_img_dsc_t *dsc = (const lv_img_dsc_t *)src;
        lv_obj_set_size(child, dsc->header.w, dsc->header.h);
      }
    }
  }

  // Center stack: label on top, image below
  if (label) {
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 12);
  }
  if (img) {
    lv_obj_align(img, LV_ALIGN_CENTER, 0, 16);
    Serial.printf("img: %dx%d at %d,%d\n",
                  lv_obj_get_width(img), lv_obj_get_height(img),
                  lv_obj_get_x(img), lv_obj_get_y(img));
  } else {
    Serial.println("img: not found on screen");
  }

  disp->act_scr = objects.main;
  lv_obj_invalidate(objects.main);

  lv_refr_now(NULL);

  Serial.println("Done!");
}

void loop() {
  lv_timer_handler();
  delay(5);
}
