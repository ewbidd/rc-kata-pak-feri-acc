#ifndef SSD1306_H
#define SSD1306_H

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>


#define SSD1306_W 128
#define SSD1306_H 64

esp_err_t ssd1306_init(int sda, int scl, uint8_t addr);
void ssd1306_clear(void);
void ssd1306_update(void);
void ssd1306_set_pixel(int x, int y, bool on);
void ssd1306_draw_char(int x, int y, char c, bool inv);
void ssd1306_draw_str(int x, int y, const char *s, bool inv);
void ssd1306_draw_hline(int x, int y, int w);
void ssd1306_fill_rect(int x, int y, int w, int h, bool on);
void ssd1306_set_contrast(uint8_t val);

#endif
