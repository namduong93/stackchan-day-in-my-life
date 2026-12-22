// Stack-chan's camera (GC0308 on the CoreS3) for the phone remote. Off until the paired phone asks; a red dot shows
// on the screen while it's on. Frames are 320x240 JPEG, sent over Bluetooth in chunks. Nothing is stored.
#pragma once
#include <M5Unified.h>
#include "esp_camera.h"
#include "img_converters.h"

namespace cam {
static bool on = false;

static bool start() {
  if (on) return true;
  camera_config_t c = {};
  c.pin_pwdn = -1; c.pin_reset = -1; c.pin_xclk = -1;          // clock comes from a crystal on the CoreS3
  c.pin_sccb_sda = 12; c.pin_sccb_scl = 11; c.sccb_i2c_port = 1;  // shares the internal I2C bus
  c.pin_d0 = 39; c.pin_d1 = 40; c.pin_d2 = 41; c.pin_d3 = 42; c.pin_d4 = 15; c.pin_d5 = 16; c.pin_d6 = 48; c.pin_d7 = 47;
  c.pin_vsync = 46; c.pin_href = 38; c.pin_pclk = 45;
  c.xclk_freq_hz = 20000000; c.ledc_timer = LEDC_TIMER_0; c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_RGB565; c.frame_size = FRAMESIZE_QVGA;
  c.fb_count = 2; c.fb_location = CAMERA_FB_IN_PSRAM; c.grab_mode = CAMERA_GRAB_LATEST;
  M5.In_I2C.release();                                          // hand the bus to the camera driver for set-up
  const esp_err_t e = esp_camera_init(&c);
  M5.In_I2C.begin();                                            // and take it back for touch, power, head, LEDs
  on = e == ESP_OK;
  esp_rom_printf("GYM cam start %s (0x%x)\n", on ? "ok" : "failed", (unsigned)e);
  return on;
}

static void stop() {
  if (!on) return;
  M5.In_I2C.release();
  esp_camera_deinit();
  M5.In_I2C.begin();
  on = false;
  esp_rom_printf("GYM cam stop\n");
}

// grab one frame as JPEG; caller frees with free()
static bool grab(uint8_t** jpg, size_t* len) {
  if (!on) return false;
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return false;
  const bool ok = frame2jpg(fb, 35, jpg, len);
  esp_camera_fb_return(fb);
  return ok;
}
}  // namespace cam
