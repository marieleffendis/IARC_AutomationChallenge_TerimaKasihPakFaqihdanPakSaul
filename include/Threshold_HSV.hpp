#include "esp_camera.h"
#include "img_converters.h"

struct HsvRange { uint8_t h_min, h_max, s_min, s_max, v_min, v_max; };

extern HsvRange g_rng[3];
extern const uint16_t COLOR565[3];

extern volatile int g_view;
extern volatile uint32_t g_area[3];
extern volatile int g_cx[3], g_cy[3];
extern volatile int g_ch, g_cs, g_cv;
extern volatile int g_bb[3][4];

#define MIN_AREA_PX 50
#define MIN_COL_ROW_PX 2
extern uint16_t colc[3][160];
extern uint16_t rowc[3][120];

bool init_camera();
void start_servers();
uint8_t rgb_to_hsv_func(int r, int g, int b, uint8_t &h, uint8_t &s, uint8_t &v);
bool in_range(uint8_t h, uint8_t s, uint8_t v, const HsvRange &r);
uint16_t sw(uint16_t p);
void put_px(uint16_t *px, int W, int H, int x, int y, uint16_t c);
void draw_rect(uint16_t *px, int W, int H, int x0, int y0, int x1, int y1, uint16_t c);
void draw_label(uint16_t *px, int W, int H, int x0, int y0, int y1, int k);
