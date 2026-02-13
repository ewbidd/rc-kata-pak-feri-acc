#include "display.h"
#include "config.h"
#include "ssd1306.h"
#include <stdio.h>
#include <string.h>

/* Layout: Line 0 = header (inverted), Lines 1-5 = content, Line 7 = footer */
#define LINE_H 8
#define HDR_Y 0
#define CONTENT_Y 12
#define FOOTER_Y 56

static const char *motor_names[4] = {"Front Left", "Front Right", "Back Left",
                                     "Back Right"};
static const char *motor_short[4] = {"FL", "FR", "BL", "BR"};

static void header(const char *txt) {
  ssd1306_fill_rect(0, 0, 128, 10, true);
  /* Center text in header */
  int w = strlen(txt) * 6;
  int x = (128 - w) / 2;
  ssd1306_draw_str(x, 1, txt, true);
}

static void footer(const char *txt) {
  ssd1306_draw_hline(0, 54, 128);
  ssd1306_draw_str(0, FOOTER_Y, txt, false);
}

static void line(int row, const char *txt, bool inv) {
  ssd1306_draw_str(2, CONTENT_Y + row * 10, txt, inv);
}

static void progress_bar(int y, uint8_t val, uint8_t max_val) {
  ssd1306_fill_rect(2, y, 124, 8, false);
  ssd1306_draw_hline(2, y, 124);
  ssd1306_draw_hline(2, y + 7, 124);
  ssd1306_set_pixel(2, y, true);
  ssd1306_set_pixel(2, y + 7, true);
  ssd1306_set_pixel(125, y, true);
  ssd1306_set_pixel(125, y + 7, true);
  for (int r = y + 1; r < y + 7; r++) {
    ssd1306_set_pixel(2, r, true);
    ssd1306_set_pixel(125, r, true);
  }
  int fill = (int)val * 120 / max_val;
  if (fill > 120)
    fill = 120;
  ssd1306_fill_rect(4, y + 2, fill, 4, true);
}

void display_init(void) {
  ssd1306_init(PIN_OLED_SDA, PIN_OLED_SCL, OLED_I2C_ADDR);
}

void display_main_menu(int sel) {
  ssd1306_clear();
  header("MAIN MENU");
  const char *items[] = {"RC Basic", "Mecanum", "Voice", "Settings"};
  for (int i = 0; i < 4; i++) {
    char buf[22];
    snprintf(buf, sizeof(buf), "%s %s", (i == sel) ? ">" : " ", items[i]);
    line(i, buf, i == sel);
  }
  footer("UP/DN  OK=Select");
  ssd1306_update();
}

void display_rc_mode(conn_status_t conn, remote_type_t rtype, command_t cmd,
                     uint8_t spd) {
  ssd1306_clear();
  header("RC BASIC");
  char buf[22];
  if (conn == CONN_CONNECTED)
    snprintf(buf, sizeof(buf), "Status: CONN %s",
             rtype == REMOTE_7B ? "7B" : "12B");
  else
    snprintf(buf, sizeof(buf), "Status: DISC");
  line(0, buf, false);
  snprintf(buf, sizeof(buf), "Cmd: %s", cmd_name(cmd));
  line(1, buf, false);
  snprintf(buf, sizeof(buf), "Speed: %d", spd);
  line(2, buf, false);
  footer("2xOK=Back");
  ssd1306_update();
}

void display_mecanum_mode(conn_status_t conn, remote_type_t rtype,
                          command_t cmd, uint8_t spd, int16_t jx, int16_t jy) {
  ssd1306_clear();
  header("MECANUM");
  char buf[22];
  if (conn == CONN_CONNECTED)
    snprintf(buf, sizeof(buf), "Status: CONN %s",
             rtype == REMOTE_7B ? "7B" : "12B");
  else
    snprintf(buf, sizeof(buf), "Status: DISC");
  line(0, buf, false);
  snprintf(buf, sizeof(buf), "Cmd:%-8s Spd:%3d", cmd_name(cmd), spd);
  line(1, buf, false);
  snprintf(buf, sizeof(buf), "X:%-4d Y:%-4d", jx, jy);
  line(2, buf, false);
  footer("2xOK=Back");
  ssd1306_update();
}

void display_voice_mode(conn_status_t conn, remote_type_t rtype,
                        command_t cmd) {
  ssd1306_clear();
  header("VOICE");
  char buf[22];
  if (conn == CONN_CONNECTED)
    snprintf(buf, sizeof(buf), "Status: CONN %s",
             rtype == REMOTE_7B ? "7B" : "12B");
  else
    snprintf(buf, sizeof(buf), "Status: DISC");
  line(0, buf, false);
  snprintf(buf, sizeof(buf), "Cmd: %s", cmd_name(cmd));
  line(1, buf, false);
  line(2, "Waiting for remote...", false);
  footer("2xOK=Back");
  ssd1306_update();
}

void display_settings_menu(int sel) {
  ssd1306_clear();
  header("SETTINGS");
  const char *items[] = {"Brightness", "Volume", "Calibration", "Test Motor",
                         "About"};
  for (int i = 0; i < 5; i++) {
    if (i > 3)
      break; /* show max 4 lines */
    int idx = sel < 4 ? i : i + (sel - 3);
    if (idx >= 5)
      break;
    char buf[22];
    snprintf(buf, sizeof(buf), "%s %s", (idx == sel) ? ">" : " ", items[idx]);
    line(i, buf, idx == sel);
  }
  footer("UP/DN  OK  2xOK=Back");
  ssd1306_update();
}

void display_brightness(uint8_t val) {
  ssd1306_clear();
  header("BRIGHTNESS");
  char buf[22];
  snprintf(buf, sizeof(buf), "Level: %d", val);
  line(0, buf, false);
  progress_bar(34, val, 255);
  footer("UP/DN  2xOK=Back");
  ssd1306_update();
}

void display_volume(uint8_t val) {
  ssd1306_clear();
  header("VOLUME");
  char buf[22];
  snprintf(buf, sizeof(buf), "Level: %d%%", val);
  line(0, buf, false);
  progress_bar(34, val, 100);
  footer("UP/DN  2xOK=Back");
  ssd1306_update();
}

void display_cal_menu(int sel) {
  ssd1306_clear();
  header("CALIBRATION");
  const char *items[] = {"Front Left", "Front Right", "Back Left", "Back Right",
                         "All Motors"};
  for (int i = 0; i < 5; i++) {
    if (i > 3)
      break;
    int idx = sel < 4 ? i : i + (sel - 3);
    if (idx >= 5)
      break;
    char buf[22];
    snprintf(buf, sizeof(buf), "%s %s", (idx == sel) ? ">" : " ", items[idx]);
    line(i, buf, idx == sel);
  }
  footer("UP/DN  OK  2xOK=Back");
  ssd1306_update();
}

void display_calibration(int motor_idx, uint8_t val) {
  ssd1306_clear();
  char hdr[22];
  if (motor_idx >= 0 && motor_idx < 4) {
    snprintf(hdr, sizeof(hdr), "CAL %s", motor_short[motor_idx]);
  } else {
    snprintf(hdr, sizeof(hdr), "CAL ALL");
  }
  header(hdr);
  char buf[22];
  if (motor_idx >= 0 && motor_idx < 4) {
    snprintf(buf, sizeof(buf), "%s: %d", motor_names[motor_idx], val);
  } else {
    snprintf(buf, sizeof(buf), "All: %d", val);
  }
  line(0, buf, false);
  progress_bar(34, val, 255);
  footer("UP/DN  2xOK=Back");
  ssd1306_update();
}

void display_test_motor(int sel, bool running) {
  ssd1306_clear();
  header("TEST MOTOR");
  const char *items[] = {"Front Left", "Front Right", "Back Left", "Back Right",
                         "All Motors"};
  for (int i = 0; i < 5; i++) {
    if (i > 3)
      break;
    int idx = sel < 4 ? i : i + (sel - 3);
    if (idx >= 5)
      break;
    char buf[22];
    if (idx == sel && running) {
      snprintf(buf, sizeof(buf), "> %s %s", items[idx], "\x10"); /* ▶ */
    } else {
      snprintf(buf, sizeof(buf), "%s %s", (idx == sel) ? ">" : " ", items[idx]);
    }
    line(i, buf, idx == sel);
  }
  footer(running ? "OK=Stop  2xOK=Back" : "UP/DN OK=Run 2x=Back");
  ssd1306_update();
}

void display_about(int scroll) {
  ssd1306_clear();
  header("ABOUT");
  static const char *lines_data[] = {
      "RC Master v1.0.0", "ESP32-S3 Mini OS", "Build: Feb 2026",
      "By: Rehandra",     "    Abidillah",
  };
  int total = 5;
  int visible = 3;
  if (scroll > total - visible)
    scroll = total - visible;
  if (scroll < 0)
    scroll = 0;
  for (int i = 0; i < visible && (scroll + i) < total; i++) {
    line(i, lines_data[scroll + i], false);
  }
  if (scroll + visible < total)
    footer("UP/DN=Scroll 2xOK=Back");
  else if (scroll > 0)
    footer("UP/DN=Scroll 2xOK=Back");
  else
    footer("DN=More     2xOK=Back");
  ssd1306_update();
}

void display_set_brightness(uint8_t val) { ssd1306_set_contrast(val); }
