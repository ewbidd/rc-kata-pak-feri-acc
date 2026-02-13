#ifndef CONFIG_H
#define CONFIG_H

#define PROJECT_NAME "RC Master"
#define PROJECT_VERSION "1.0.0"
#define PROJECT_BUILD "Feb 2026"

/* Motor Front Left (L298N #1 - A) */
#define PIN_FL_ENA 4
#define PIN_FL_IN1 14
#define PIN_FL_IN2 21

/* Motor Front Right (L298N #1 - B) */
#define PIN_FR_ENB 5
#define PIN_FR_IN3 16
#define PIN_FR_IN4 17

/* Motor Back Left (L298N #2 - A) */
#define PIN_BL_ENA 18
#define PIN_BL_IN1 19
#define PIN_BL_IN2 20

/* Motor Back Right (L298N #2 - B) */
#define PIN_BR_ENB 7
#define PIN_BR_IN3 15
#define PIN_BR_IN4 8

/* OLED SSD1306 I2C */
#define PIN_OLED_SDA 9
#define PIN_OLED_SCL 10
#define OLED_I2C_ADDR 0x3C

/* Buzzer */
#define PIN_BUZZER 11

/* Navigation Buttons (Active LOW, internal pull-up) */
#define PIN_BTN_UP 12
#define PIN_BTN_DOWN 13
#define PIN_BTN_OK 38

/* PWM */
#define PWM_FREQ_HZ 5000
#define PWM_RESOLUTION LEDC_TIMER_8_BIT

/* Timing */
#define CONNECTION_TIMEOUT_MS 2000
#define DISPLAY_UPDATE_MS 100
#define BTN_DEBOUNCE_MS 50
#define BTN_DOUBLE_CLICK_MS 400
#define BUZZER_CLICK_MS 30
#define BUZZER_BEEP_MS 80

/* Task Config */
#define STACK_APP (6 * 1024)
#define STACK_DISPLAY (4 * 1024)
#define STACK_BUTTON (2 * 1024)

/* WiFi / ESP-NOW */
#define ESPNOW_CHANNEL 1

/* NVS Keys */
#define NVS_NS "settings"
#define NVS_BRIGHTNESS "brightness"
#define NVS_VOLUME "volume"
#define NVS_CAL_FL "cal_fl"
#define NVS_CAL_FR "cal_fr"
#define NVS_CAL_BL "cal_bl"
#define NVS_CAL_BR "cal_br"

/* Defaults */
#define DEFAULT_BRIGHTNESS 128
#define DEFAULT_VOLUME 50
#define DEFAULT_CAL_SPEED 200

#endif
