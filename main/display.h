#ifndef DISPLAY_H
#define DISPLAY_H
#include "types.h"

void display_init(void);
void display_main_menu(int sel); /* 0..3 */
void display_rc_mode(conn_status_t conn, remote_type_t rtype, command_t cmd,
                     uint8_t spd);
void display_mecanum_mode(conn_status_t conn, remote_type_t rtype,
                          command_t cmd, uint8_t spd, int16_t jx, int16_t jy);
void display_voice_mode(conn_status_t conn, remote_type_t rtype, command_t cmd);
void display_settings_menu(int sel); /* 0..4 */
void display_brightness(uint8_t val);
void display_volume(uint8_t val);
void display_cal_menu(int sel);                       /* motor selection 0..4 */
void display_calibration(int motor_idx, uint8_t val); /* per-motor cal */
void display_test_motor(int sel, bool running);       /* 0..4, running flag */
void display_about(int scroll);
void display_set_brightness(uint8_t val);

#endif
