#include "settings.h"
#include "config.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

#define TAG "SETTINGS"

static uint8_t s_brightness;
static uint8_t s_volume;
static uint8_t s_cal_speed[4]; /* FL, FR, BL, BR */

static const char *cal_keys[4] = {NVS_CAL_FL, NVS_CAL_FR, NVS_CAL_BL,
                                  NVS_CAL_BR};

static uint8_t nvs_get_u8_def(nvs_handle_t h, const char *key, uint8_t def) {
  uint8_t v = def;
  nvs_get_u8(h, key, &v);
  return v;
}

void settings_init(void) {
  nvs_handle_t h;
  if (nvs_open(NVS_NS, NVS_READONLY, &h) == ESP_OK) {
    s_brightness = nvs_get_u8_def(h, NVS_BRIGHTNESS, DEFAULT_BRIGHTNESS);
    s_volume = nvs_get_u8_def(h, NVS_VOLUME, DEFAULT_VOLUME);
    for (int i = 0; i < 4; i++) {
      s_cal_speed[i] = nvs_get_u8_def(h, cal_keys[i], DEFAULT_CAL_SPEED);
    }
    nvs_close(h);
  } else {
    s_brightness = DEFAULT_BRIGHTNESS;
    s_volume = DEFAULT_VOLUME;
    for (int i = 0; i < 4; i++) {
      s_cal_speed[i] = DEFAULT_CAL_SPEED;
    }
  }
  ESP_LOGI(TAG, "Bri=%d Vol=%d Cal FL=%d FR=%d BL=%d BR=%d", s_brightness,
           s_volume, s_cal_speed[0], s_cal_speed[1], s_cal_speed[2],
           s_cal_speed[3]);
}

void settings_save(void) {
  nvs_handle_t h;
  if (nvs_open(NVS_NS, NVS_READWRITE, &h) == ESP_OK) {
    nvs_set_u8(h, NVS_BRIGHTNESS, s_brightness);
    nvs_set_u8(h, NVS_VOLUME, s_volume);
    for (int i = 0; i < 4; i++) {
      nvs_set_u8(h, cal_keys[i], s_cal_speed[i]);
    }
    nvs_commit(h);
    nvs_close(h);
    ESP_LOGI(TAG, "Settings saved");
  }
}

uint8_t settings_get_brightness(void) { return s_brightness; }
void settings_set_brightness(uint8_t v) { s_brightness = v; }
uint8_t settings_get_volume(void) { return s_volume; }
void settings_set_volume(uint8_t v) { s_volume = v > 100 ? 100 : v; }

uint8_t settings_get_cal_speed(int motor_idx) {
  if (motor_idx < 0 || motor_idx > 3)
    return DEFAULT_CAL_SPEED;
  return s_cal_speed[motor_idx];
}

void settings_set_cal_speed(int motor_idx, uint8_t v) {
  uint8_t val = v > 0 ? v : 1;
  if (motor_idx < 0 || motor_idx > 3) {
    /* Set all motors */
    for (int i = 0; i < 4; i++)
      s_cal_speed[i] = val;
  } else {
    s_cal_speed[motor_idx] = val;
  }
}
