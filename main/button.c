#include "button.h"
#include "config.h"
#include "driver/gpio.h"
#include "esp_timer.h"

static int64_t last_up = 0, last_down = 0;
static int64_t ok_first = 0;
static bool ok_waiting = false;
static bool up_prev = false, down_prev = false, ok_prev = false;

static bool debounced(int pin, bool *prev, int64_t *last_t) {
  bool cur = (gpio_get_level(pin) == 0); /* Active LOW */
  int64_t now = esp_timer_get_time();
  if (cur && !*prev && (now - *last_t) > BTN_DEBOUNCE_MS * 1000) {
    *prev = cur;
    *last_t = now;
    return true;
  }
  *prev = cur;
  return false;
}

void button_init(void) {
  gpio_config_t cfg = {
      .pin_bit_mask =
          (1ULL << PIN_BTN_UP) | (1ULL << PIN_BTN_DOWN) | (1ULL << PIN_BTN_OK),
      .mode = GPIO_MODE_INPUT,
      .pull_up_en = GPIO_PULLUP_ENABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };
  gpio_config(&cfg);
}

btn_event_t button_poll(void) {
  if (debounced(PIN_BTN_UP, &up_prev, &last_up))
    return BTN_UP_PRESS;
  if (debounced(PIN_BTN_DOWN, &down_prev, &last_down))
    return BTN_DOWN_PRESS;

  bool ok_cur = (gpio_get_level(PIN_BTN_OK) == 0);
  int64_t now = esp_timer_get_time();

  if (ok_cur && !ok_prev && (now - last_up) > BTN_DEBOUNCE_MS * 1000) {
    /* OK pressed */
    if (!ok_waiting) {
      ok_first = now;
      ok_waiting = true;
    } else {
      /* Second press within window → double click */
      if ((now - ok_first) < BTN_DOUBLE_CLICK_MS * 1000) {
        ok_waiting = false;
        ok_prev = ok_cur;
        return BTN_OK_DOUBLE;
      }
      ok_first = now;
    }
  }
  ok_prev = ok_cur;

  /* If waiting and window expired → single click */
  if (ok_waiting && (now - ok_first) >= BTN_DOUBLE_CLICK_MS * 1000) {
    ok_waiting = false;
    return BTN_OK_PRESS;
  }

  return BTN_NONE;
}
