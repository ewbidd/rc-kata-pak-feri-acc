#include "app.h"
#include "button.h"
#include "buzzer.h"
#include "config.h"
#include "display.h"
#include "esp_log.h"
#include "espnow_rx.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "motor.h"
#include "settings.h"

#define TAG "MAIN"

void app_main(void) {
  ESP_LOGI(TAG, "=== RC Master v1.0.0 ===");

  /* Init peripherals */
  settings_init();
  button_init();
  buzzer_init();
  display_init();
  motor_init();

  /* Apply saved settings */
  display_set_brightness(settings_get_brightness());
  buzzer_set_volume(settings_get_volume());
  for (int i = 0; i < 4; i++)
    motor_set_cal_speed(i, settings_get_cal_speed(i));

  /* Init ESP-NOW receiver */
  espnow_rx_init();

  /* Startup tone */
  buzzer_startup();

  /* Start application task */
  xTaskCreatePinnedToCore(app_task, "app_task", STACK_APP, NULL, 5, NULL, 1);

  ESP_LOGI(TAG, "System ready");
}
