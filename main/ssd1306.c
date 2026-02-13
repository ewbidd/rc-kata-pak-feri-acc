#include "ssd1306.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "font6x8.h"
#include <string.h>


#define TAG "SSD1306"
#define I2C_NUM I2C_NUM_0
#define PAGES (SSD1306_H / 8)
#define BUFSZ (SSD1306_W * PAGES)

static uint8_t fb[BUFSZ];
static uint8_t s_addr;

static esp_err_t cmd(uint8_t c) {
  uint8_t d[2] = {0x00, c};
  return i2c_master_write_to_device(I2C_NUM, s_addr, d, 2, pdMS_TO_TICKS(50));
}

esp_err_t ssd1306_init(int sda, int scl, uint8_t addr) {
  s_addr = addr;
  i2c_config_t cfg = {
      .mode = I2C_MODE_MASTER,
      .sda_io_num = sda,
      .scl_io_num = scl,
      .sda_pullup_en = GPIO_PULLUP_ENABLE,
      .scl_pullup_en = GPIO_PULLUP_ENABLE,
      .master.clk_speed = 400000,
  };
  ESP_ERROR_CHECK(i2c_param_config(I2C_NUM, &cfg));
  ESP_ERROR_CHECK(i2c_driver_install(I2C_NUM, I2C_MODE_MASTER, 0, 0, 0));

  /* Init sequence for 128x64 SSD1306 */
  const uint8_t init_cmds[] = {0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00,
                               0x40, 0x8D, 0x14, 0x20, 0x00, 0xA1, 0xC8,
                               0xDA, 0x12, 0x81, 0x7F, 0xD9, 0xF1, 0xDB,
                               0x40, 0xA4, 0xA6, 0xAF};
  for (int i = 0; i < (int)sizeof(init_cmds); i++) {
    esp_err_t r = cmd(init_cmds[i]);
    if (r != ESP_OK)
      return r;
  }
  ssd1306_clear();
  ssd1306_update();
  ESP_LOGI(TAG, "SSD1306 initialized");
  return ESP_OK;
}

void ssd1306_clear(void) { memset(fb, 0, BUFSZ); }

void ssd1306_update(void) {
  for (int p = 0; p < PAGES; p++) {
    cmd(0xB0 + p);
    cmd(0x00);
    cmd(0x10);
    uint8_t buf[SSD1306_W + 1];
    buf[0] = 0x40;
    memcpy(buf + 1, fb + p * SSD1306_W, SSD1306_W);
    i2c_master_write_to_device(I2C_NUM, s_addr, buf, sizeof(buf),
                               pdMS_TO_TICKS(50));
  }
}

void ssd1306_set_pixel(int x, int y, bool on) {
  if (x < 0 || x >= SSD1306_W || y < 0 || y >= SSD1306_H)
    return;
  if (on)
    fb[x + (y / 8) * SSD1306_W] |= (1 << (y & 7));
  else
    fb[x + (y / 8) * SSD1306_W] &= ~(1 << (y & 7));
}

void ssd1306_draw_char(int x, int y, char c, bool inv) {
  if (c < 0x20 || c > 0x7E)
    c = '?';
  const uint8_t *g = font6x8[c - 0x20];
  for (int col = 0; col < 6; col++) {
    uint8_t line = inv ? ~g[col] : g[col];
    for (int row = 0; row < 8; row++) {
      ssd1306_set_pixel(x + col, y + row, (line >> row) & 1);
    }
  }
}

void ssd1306_draw_str(int x, int y, const char *s, bool inv) {
  while (*s) {
    ssd1306_draw_char(x, y, *s++, inv);
    x += 6;
    if (x > SSD1306_W - 6)
      break;
  }
}

void ssd1306_draw_hline(int x, int y, int w) {
  for (int i = 0; i < w; i++)
    ssd1306_set_pixel(x + i, y, true);
}

void ssd1306_fill_rect(int x, int y, int w, int h, bool on) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      ssd1306_set_pixel(x + i, y + j, on);
}

void ssd1306_set_contrast(uint8_t val) {
  cmd(0x81);
  cmd(val);
}
