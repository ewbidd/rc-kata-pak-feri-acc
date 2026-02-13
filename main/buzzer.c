#include "buzzer.h"
#include "config.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static uint8_t s_volume = DEFAULT_VOLUME;

static void tone(int freq, int ms) {
  if (s_volume == 0)
    return;
  int duty = (1 << 7) * s_volume / 100; /* 8-bit, scale by volume */
  if (duty < 1)
    duty = 1;
  ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_1, freq);
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4, duty);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4);
  vTaskDelay(pdMS_TO_TICKS(ms));
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4, 0);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_4);
}

void buzzer_init(void) {
  ledc_timer_config_t tc = {
      .speed_mode = LEDC_LOW_SPEED_MODE,
      .timer_num = LEDC_TIMER_1,
      .duty_resolution = LEDC_TIMER_8_BIT,
      .freq_hz = 4000,
      .clk_cfg = LEDC_AUTO_CLK,
  };
  ledc_timer_config(&tc);
  ledc_channel_config_t cc = {
      .speed_mode = LEDC_LOW_SPEED_MODE,
      .channel = LEDC_CHANNEL_4,
      .timer_sel = LEDC_TIMER_1,
      .gpio_num = PIN_BUZZER,
      .duty = 0,
      .hpoint = 0,
  };
  ledc_channel_config(&cc);
}

void buzzer_click(void) { tone(4000, BUZZER_CLICK_MS); }
void buzzer_beep(void) { tone(2000, BUZZER_BEEP_MS); }
void buzzer_connect(void) {
  tone(3000, 80);
  vTaskDelay(pdMS_TO_TICKS(40));
  tone(4000, 80);
}
void buzzer_disconnect(void) {
  tone(1500, 80);
  vTaskDelay(pdMS_TO_TICKS(40));
  tone(800, 120);
}
void buzzer_startup(void) {
  tone(2000, 100);
  vTaskDelay(pdMS_TO_TICKS(50));
  tone(3000, 150);
}
void buzzer_set_volume(uint8_t vol) { s_volume = vol > 100 ? 100 : vol; }
