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
#include "types.h"
#include <stdlib.h>

#define TAG "APP"

static app_state_t s_state = APP_MENU_MAIN;
static int s_menu_sel = 0;     /* Main menu cursor */
static int s_settings_sel = 0; /* Settings menu cursor */
static int s_test_sel = 0;     /* Motor test cursor */
static int s_cal_sel = 0;      /* Calibration motor selection cursor */
static int s_cal_motor = -1;   /* Which motor being calibrated: 0-3 or -1=all */
static bool s_test_running = false; /* Motor test toggle state */
static int s_about_scroll = 0;      /* About screen scroll offset */
static command_t s_last_cmd = CMD_STOP;
static uint8_t s_last_speed = 0;
static int16_t s_last_jx = 0, s_last_jy = 0;
static conn_status_t s_prev_conn = CONN_DISCONNECTED;

/* ─── Helpers ─── */

static void go_back(void) {
  switch (s_state) {
  case APP_MODE_RC:
  case APP_MODE_MECANUM:
  case APP_MODE_VOICE:
    motor_stop_all();
    s_state = APP_MENU_MAIN;
    buzzer_beep();
    break;
  case APP_SETTINGS_MENU:
    s_state = APP_MENU_MAIN;
    buzzer_beep();
    break;
  case APP_SETTINGS_BRIGHTNESS:
  case APP_SETTINGS_VOLUME:
  case APP_SETTINGS_ABOUT:
    settings_save();
    s_state = APP_SETTINGS_MENU;
    buzzer_beep();
    break;
  case APP_SETTINGS_CAL_MENU:
    settings_save();
    s_state = APP_SETTINGS_MENU;
    buzzer_beep();
    break;
  case APP_SETTINGS_CALIBRATION:
    settings_save();
    s_state = APP_SETTINGS_CAL_MENU;
    buzzer_beep();
    break;
  case APP_SETTINGS_TEST_MOTOR:
    motor_stop_all();
    s_test_running = false;
    settings_save();
    s_state = APP_SETTINGS_MENU;
    buzzer_beep();
    break;
  default:
    break;
  }
}

static void handle_connection_change(conn_status_t conn) {
  if (conn != s_prev_conn) {
    if (conn == CONN_CONNECTED)
      buzzer_connect();
    else
      buzzer_disconnect();
    s_prev_conn = conn;
  }
}

/* ─── Menu button handlers ─── */

static void handle_main_menu(btn_event_t btn) {
  switch (btn) {
  case BTN_UP_PRESS:
    s_menu_sel = (s_menu_sel + 3) % 4;
    buzzer_click();
    break;
  case BTN_DOWN_PRESS:
    s_menu_sel = (s_menu_sel + 1) % 4;
    buzzer_click();
    break;
  case BTN_OK_PRESS:
    buzzer_beep();
    switch (s_menu_sel) {
    case 0:
      s_state = APP_MODE_RC;
      break;
    case 1:
      s_state = APP_MODE_MECANUM;
      break;
    case 2:
      s_state = APP_MODE_VOICE;
      break;
    case 3:
      s_state = APP_SETTINGS_MENU;
      s_settings_sel = 0;
      break;
    }
    s_last_cmd = CMD_STOP;
    motor_stop_all();
    break;
  default:
    break;
  }
}

static void handle_settings_menu(btn_event_t btn) {
  switch (btn) {
  case BTN_UP_PRESS:
    s_settings_sel = (s_settings_sel + 4) % 5;
    buzzer_click();
    break;
  case BTN_DOWN_PRESS:
    s_settings_sel = (s_settings_sel + 1) % 5;
    buzzer_click();
    break;
  case BTN_OK_PRESS:
    buzzer_beep();
    switch (s_settings_sel) {
    case 0:
      s_state = APP_SETTINGS_BRIGHTNESS;
      break;
    case 1:
      s_state = APP_SETTINGS_VOLUME;
      break;
    case 2:
      s_state = APP_SETTINGS_CAL_MENU;
      s_cal_sel = 0;
      break;
    case 3:
      s_state = APP_SETTINGS_TEST_MOTOR;
      s_test_sel = 0;
      s_test_running = false;
      break;
    case 4:
      s_state = APP_SETTINGS_ABOUT;
      s_about_scroll = 0;
      break;
    }
    break;
  case BTN_OK_DOUBLE:
    go_back();
    break;
  default:
    break;
  }
}

static void handle_brightness(btn_event_t btn) {
  uint8_t v = settings_get_brightness();
  switch (btn) {
  case BTN_UP_PRESS:
    v = (v <= 245) ? v + 10 : 255;
    settings_set_brightness(v);
    display_set_brightness(v);
    buzzer_click();
    break;
  case BTN_DOWN_PRESS:
    v = (v >= 10) ? v - 10 : 0;
    settings_set_brightness(v);
    display_set_brightness(v);
    buzzer_click();
    break;
  case BTN_OK_DOUBLE:
    go_back();
    break;
  default:
    break;
  }
}

static void handle_volume(btn_event_t btn) {
  uint8_t v = settings_get_volume();
  switch (btn) {
  case BTN_UP_PRESS:
    v = (v <= 90) ? v + 10 : 100;
    settings_set_volume(v);
    buzzer_set_volume(v);
    buzzer_click();
    break;
  case BTN_DOWN_PRESS:
    v = (v >= 10) ? v - 10 : 0;
    settings_set_volume(v);
    buzzer_set_volume(v);
    buzzer_click();
    break;
  case BTN_OK_DOUBLE:
    go_back();
    break;
  default:
    break;
  }
}

/* Calibration motor selection menu */
static void handle_cal_menu(btn_event_t btn) {
  switch (btn) {
  case BTN_UP_PRESS:
    s_cal_sel = (s_cal_sel + 4) % 5;
    buzzer_click();
    break;
  case BTN_DOWN_PRESS:
    s_cal_sel = (s_cal_sel + 1) % 5;
    buzzer_click();
    break;
  case BTN_OK_PRESS:
    buzzer_beep();
    s_cal_motor = (s_cal_sel < 4) ? s_cal_sel : -1; /* 0-3 or -1=all */
    s_state = APP_SETTINGS_CALIBRATION;
    break;
  case BTN_OK_DOUBLE:
    go_back();
    break;
  default:
    break;
  }
}

/* Per-motor calibration adjustment */
static void handle_calibration(btn_event_t btn) {
  /* For "All" mode, use motor 0 as reference to display */
  int ref = (s_cal_motor >= 0) ? s_cal_motor : 0;
  uint8_t v = settings_get_cal_speed(ref);
  switch (btn) {
  case BTN_UP_PRESS:
    v = (v <= 245) ? v + 10 : 255;
    if (s_cal_motor >= 0) {
      settings_set_cal_speed(s_cal_motor, v);
      motor_set_cal_speed(s_cal_motor, v);
    } else {
      /* Set all motors */
      settings_set_cal_speed(-1, v);
      motor_set_cal_speed(-1, v);
    }
    buzzer_click();
    break;
  case BTN_DOWN_PRESS:
    v = (v >= 10) ? v - 10 : 1;
    if (s_cal_motor >= 0) {
      settings_set_cal_speed(s_cal_motor, v);
      motor_set_cal_speed(s_cal_motor, v);
    } else {
      settings_set_cal_speed(-1, v);
      motor_set_cal_speed(-1, v);
    }
    buzzer_click();
    break;
  case BTN_OK_DOUBLE:
    go_back();
    break;
  default:
    break;
  }
}

static void handle_test_motor(btn_event_t btn) {
  switch (btn) {
  case BTN_UP_PRESS:
    motor_stop_all();
    s_test_running = false;
    s_test_sel = (s_test_sel + 4) % 5;
    buzzer_click();
    break;
  case BTN_DOWN_PRESS:
    motor_stop_all();
    s_test_running = false;
    s_test_sel = (s_test_sel + 1) % 5;
    buzzer_click();
    break;
  case BTN_OK_PRESS:
    buzzer_beep();
    if (s_test_running) {
      /* Motor is running → stop it */
      motor_stop_all();
      s_test_running = false;
    } else {
      /* Motor is stopped → run it */
      if (s_test_sel < 4)
        motor_test_single(s_test_sel, 0);
      else
        motor_test_all(0);
      s_test_running = true;
    }
    break;
  case BTN_OK_DOUBLE:
    motor_stop_all();
    s_test_running = false;
    go_back();
    break;
  default:
    break;
  }
}

/* ─── RC modes: process incoming packet ─── */

static void process_rc_packet(const espnow_packet_t *pkt) {
  s_last_cmd = (command_t)pkt->command;
  s_last_speed = pkt->speed;
  if (pkt->msg_type == MSG_TYPE_EMERGENCY || pkt->command == CMD_EMERGENCY) {
    motor_stop_all();
    s_last_cmd = CMD_STOP;
    return;
  }
  motor_rc_command(s_last_cmd, s_last_speed);
}

static void process_mecanum_packet(const espnow_packet_t *pkt) {
  s_last_cmd = (command_t)pkt->command;
  s_last_speed = pkt->speed;
  s_last_jx = pkt->joy_x;
  s_last_jy = pkt->joy_y;
  if (pkt->msg_type == MSG_TYPE_EMERGENCY || pkt->command == CMD_EMERGENCY) {
    motor_stop_all();
    s_last_cmd = CMD_STOP;
    return;
  }
  if (pkt->input_mode == 1) {
    /* Joystick: use raw mixing */
    motor_mecanum_raw(pkt->joy_x, pkt->joy_y);
  } else {
    /* Voice: discrete commands */
    motor_mecanum_command(s_last_cmd, s_last_speed);
  }
}

static void process_voice_packet(const espnow_packet_t *pkt) {
  s_last_cmd = (command_t)pkt->command;
  s_last_speed = pkt->speed;
  if (pkt->msg_type == MSG_TYPE_EMERGENCY || pkt->command == CMD_EMERGENCY) {
    motor_stop_all();
    s_last_cmd = CMD_STOP;
    return;
  }
  motor_rc_command(s_last_cmd, s_last_speed);
}

/* ─── Main app task ─── */

void app_task(void *param) {
  ESP_LOGI(TAG, "App task started");

  /* Load per-motor cal speeds into motor module at startup */
  for (int i = 0; i < 4; i++) {
    motor_set_cal_speed(i, settings_get_cal_speed(i));
  }

  display_main_menu(s_menu_sel);

  while (1) {
    btn_event_t btn = button_poll();
    conn_status_t conn = espnow_rx_conn_status();
    handle_connection_change(conn);

    /* Global back */
    if (btn == BTN_OK_DOUBLE && s_state != APP_MENU_MAIN &&
        s_state != APP_SETTINGS_MENU) {
      go_back();
      btn = BTN_NONE;
    }

    /* Process incoming packets for active modes */
    espnow_packet_t pkt;
    bool got_pkt = espnow_rx_get_packet(&pkt);
    remote_type_t rtype = espnow_rx_remote_type();

    /* Connection lost → stop motors in active modes */
    if (conn == CONN_DISCONNECTED &&
        (s_state == APP_MODE_RC || s_state == APP_MODE_MECANUM ||
         s_state == APP_MODE_VOICE)) {
      motor_stop_all();
      s_last_cmd = CMD_STOP;
    }

    switch (s_state) {
    case APP_MENU_MAIN:
      if (btn != BTN_NONE)
        handle_main_menu(btn);
      display_main_menu(s_menu_sel);
      break;

    case APP_MODE_RC:
      if (got_pkt)
        process_rc_packet(&pkt);
      display_rc_mode(conn, rtype, s_last_cmd, s_last_speed);
      break;

    case APP_MODE_MECANUM:
      if (got_pkt)
        process_mecanum_packet(&pkt);
      display_mecanum_mode(conn, rtype, s_last_cmd, s_last_speed, s_last_jx,
                           s_last_jy);
      break;

    case APP_MODE_VOICE:
      if (got_pkt)
        process_voice_packet(&pkt);
      display_voice_mode(conn, rtype, s_last_cmd);
      break;

    case APP_SETTINGS_MENU:
      if (btn != BTN_NONE)
        handle_settings_menu(btn);
      display_settings_menu(s_settings_sel);
      break;

    case APP_SETTINGS_BRIGHTNESS:
      if (btn != BTN_NONE)
        handle_brightness(btn);
      display_brightness(settings_get_brightness());
      break;

    case APP_SETTINGS_VOLUME:
      if (btn != BTN_NONE)
        handle_volume(btn);
      display_volume(settings_get_volume());
      break;

    case APP_SETTINGS_CAL_MENU:
      if (btn != BTN_NONE)
        handle_cal_menu(btn);
      display_cal_menu(s_cal_sel);
      break;

    case APP_SETTINGS_CALIBRATION: {
      if (btn != BTN_NONE)
        handle_calibration(btn);
      int ref = (s_cal_motor >= 0) ? s_cal_motor : 0;
      display_calibration(s_cal_motor, settings_get_cal_speed(ref));
      break;
    }

    case APP_SETTINGS_TEST_MOTOR:
      if (btn != BTN_NONE)
        handle_test_motor(btn);
      display_test_motor(s_test_sel, s_test_running);
      break;

    case APP_SETTINGS_ABOUT:
      if (btn == BTN_DOWN_PRESS) {
        if (s_about_scroll < 2) {
          s_about_scroll++;
          buzzer_click();
        }
      } else if (btn == BTN_UP_PRESS) {
        if (s_about_scroll > 0) {
          s_about_scroll--;
          buzzer_click();
        }
      }
      display_about(s_about_scroll);
      break;
    }

    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
