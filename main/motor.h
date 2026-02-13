#ifndef MOTOR_H
#define MOTOR_H
#include "esp_err.h"
#include "types.h"
#include <stdint.h>

esp_err_t motor_init(void);
void motor_stop_all(void);
void motor_rc_command(command_t cmd, uint8_t speed);
void motor_mecanum_command(command_t cmd, uint8_t speed);
void motor_mecanum_raw(int16_t joy_x, int16_t joy_y);
void motor_test_single(int idx, uint8_t speed); /* 0=FL 1=FR 2=BL 3=BR */
void motor_test_all(uint8_t speed);
void motor_set_cal_speed(int idx, uint8_t speed); /* idx 0-3, or -1 for all */

#endif
