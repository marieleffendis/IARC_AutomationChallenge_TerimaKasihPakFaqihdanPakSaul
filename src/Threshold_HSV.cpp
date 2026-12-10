#include <Threshold_HSV.hpp>
#include <Web_Apps.hpp>
#include <algorithm>
#include <Pins.hpp>

HsvRange g_rng[3] = {
  {170, 10, 110, 255, 60, 255},   // Merah
  { 20, 35, 100, 255, 100, 255},  // Kuning
  { 40, 85,  90, 255, 120, 255}   // Hijau
};
const uint16_t COLOR565[3] = {0xF800, 0xFFE0, 0x07E0};  // Merah, Kuning, Hijau

volatile int g_view = 1;
volatile uint32_t g_area[3] = {0, 0, 0};
volatile int g_cx[3] = {-1, -1, -1}, g_cy[3] = {-1, -1, -1};
volatile int g_ch = 0, g_cs = 0, g_cv = 0;
volatile int g_bb[3][4] = {{-1,-1,-1,-1}, {-1,-1,-1,-1}, {-1,-1,-1,-1}};
uint16_t colc[3][160];
uint16_t rowc[3][120];

uint8_t rgb_to_hsv_func(int r, int g, int b, uint8_t &h, uint8_t &s, uint8_t &v) {
  int mx = std::max(r, std::max(g, b));
  int mn = std::min(r, std::min(g, b));
  int d = mx - mn;
  v = mx;
  s = mx ? (255 * d) / mx : 0;
  if (d == 0) { h = 0; return 0; }
  int hh;
  if (mx == r)      hh = (30 * (g - b)) / d;
  else if (mx == g) hh = 60 + (30 * (b - r)) / d;
  else              hh = 120 + (30 * (r - g)) / d;
  if (hh < 0) hh += 180;
  h = hh;
  return 0;
}

bool in_range(uint8_t h, uint8_t s, uint8_t v, const HsvRange &r) {
  bool h_ok = (r.h_min <= r.h_max) ? (h >= r.h_min && h <= r.h_max)
                                   : (h >= r.h_min || h <= r.h_max);
  return h_ok && s >= r.s_min && s <= r.s_max && v >= r.v_min && v <= r.v_max;
}

uint16_t sw(uint16_t p) { return (p >> 8) | (p << 8); }

void put_px(uint16_t *px, int W, int H, int x, int y, uint16_t c) {
  if (x >= 0 && x < W && y >= 0 && y < H) px[y * W + x] = c;
}

void draw_rect(uint16_t *px, int W, int H, int x0, int y0, int x1, int y1, uint16_t c) {
  for (int x = x0; x <= x1; x++) { put_px(px, W, H, x, y0, c); put_px(px, W, H, x, y1, c); }
  for (int y = y0; y <= y1; y++) { put_px(px, W, H, x0, y, c); put_px(px, W, H, x1, y, c); }
}

static const uint8_t GLY[3][5] = {{7, 5, 7, 6, 5}, {7, 4, 5, 5, 7}, {6, 5, 6, 5, 6}};
void draw_label(uint16_t *px, int W, int H, int x0, int y0, int y1, int k) {
  int gy = y0 - 8;
  if (gy < 0) gy = y1 + 3;
  for (int r = 0; r < 5; r++)
    for (int c = 0; c < 3; c++)
      if (GLY[k][r] & (4 >> c)) put_px(px, W, H, x0 + c, gy + r, 0xFFFF);
}

bool init_camera() {
  camera_config_t config = {};
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;

  config.pixel_format = PIXFORMAT_RGB565;
  config.frame_size   = FRAMESIZE_QQVGA;
  config.fb_count     = 2;
  config.fb_location  = CAMERA_FB_IN_PSRAM;
  config.grab_mode    = CAMERA_GRAB_LATEST;

  if (esp_camera_init(&config) != ESP_OK) return false;

  sensor_t *sen = esp_camera_sensor_get();
  sen->set_whitebal(sen, 1);
  sen->set_awb_gain(sen, 1);
  sen->set_wb_mode(sen, 0);
  sen->set_special_effect(sen, 0);
  sen->set_exposure_ctrl(sen, 0);
  sen->set_aec2(sen, 0);
  sen->set_gain_ctrl(sen, 0);
  sen->set_aec_value(sen, 600);
  sen->set_agc_gain(sen, 10);
  return true;
}
