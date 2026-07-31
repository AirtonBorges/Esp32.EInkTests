#include "epd_driver.h"
#include <GxEPD2_BW.h>
#include <SPI.h>
#include <Wire.h>

#define EPD_SCK   6
#define EPD_MOSI  5
#define EPD_CS    7
#define EPD_DC    15
#define EPD_RST   11
#define EPD_BUSY  10

#define EPD_WIDTH  200
#define EPD_HEIGHT 200
#define EPD_FRAMEBUFFER_SIZE (EPD_WIDTH * EPD_HEIGHT / 8)

#define TCA9554_ADDR  0x20
#define TCA9554_OUTPUT_PORT 0x01
#define TCA9554_CONFIG_PORT 0x03

GxEPD2_BW<GxEPD2_154_GDEY0154D67, GxEPD2_154_GDEY0154D67::HEIGHT> display(
  GxEPD2_154_GDEY0154D67(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY)
);

static uint8_t epd_framebuffer[EPD_FRAMEBUFFER_SIZE];

void tca9554_write(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(TCA9554_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

uint8_t tca9554_read(uint8_t reg) {
  Wire.beginTransmission(TCA9554_ADDR);
  Wire.write(reg);
  Wire.endTransmission();
  Wire.requestFrom(TCA9554_ADDR, 1);
  return Wire.read();
}

void epd_power_on() {
  uint8_t config = tca9554_read(TCA9554_CONFIG_PORT);
  config &= ~0x01;
  tca9554_write(TCA9554_CONFIG_PORT, config);
  
  uint8_t output = tca9554_read(TCA9554_OUTPUT_PORT);
  output |= 0x01;
  tca9554_write(TCA9554_OUTPUT_PORT, output);
}

void epd_driver_init() {
  Wire.begin(18, 8);
  epd_power_on();
  delay(100);

  pinMode(EPD_CS, OUTPUT);
  pinMode(EPD_RST, OUTPUT);
  pinMode(EPD_DC, OUTPUT);
  digitalWrite(EPD_CS, HIGH);

  SPI.begin(EPD_SCK, -1, EPD_MOSI, EPD_CS);
  display.init(115200, true, 20, false);
  display.setRotation(0);
  display.setFullWindow();

  memset(epd_framebuffer, 0x00, EPD_FRAMEBUFFER_SIZE);

  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
  } while (display.nextPage());
}

void epd_flush_cb(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p) {
  int32_t x1 = area->x1;
  int32_t y1 = area->y1;
  int32_t x2 = area->x2;
  int32_t y2 = area->y2;
  int32_t w = x2 - x1 + 1;
  int32_t h = y2 - y1 + 1;

  for (int32_t y = 0; y < h; y++) {
    for (int32_t x = 0; x < w; x++) {
      int32_t px = x1 + x;
      int32_t py = y1 + y;
      uint16_t byte_index = py * (EPD_WIDTH / 8) + (px >> 3);
      uint8_t bit_mask = 0x80 >> (px & 0x07);

      if (color_p[y * w + x].full) {
        epd_framebuffer[byte_index] &= ~bit_mask;
      } else {
        epd_framebuffer[byte_index] |= bit_mask;
      }
    }
  }

  if (x2 == EPD_WIDTH - 1 && y2 == EPD_HEIGHT - 1) {
    display.firstPage();
    do {
      display.fillScreen(GxEPD_WHITE);
      display.drawBitmap(0, 0, epd_framebuffer, EPD_WIDTH, EPD_HEIGHT, GxEPD_BLACK);
    } while (display.nextPage());
  }

  lv_disp_flush_ready(disp_drv);
}
