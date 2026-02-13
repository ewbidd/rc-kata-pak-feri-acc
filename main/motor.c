#include "motor.h"
#include "config.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include <stdlib.h>

#define TAG "MOTOR"

static uint8_t s_cal_speed[4] = {DEFAULT_CAL_SPEED, DEFAULT_CAL_SPEED,
                                 DEFAULT_CAL_SPEED, DEFAULT_CAL_SPEED};

typedef struct {
  int ena;
  int in1;
  int in2;
  ledc_channel_t ch;
} motor_t;

static const motor_t motors[4] = {
    {PIN_FL_ENA, PIN_FL_IN1, PIN_FL_IN2, LEDC_CHANNEL_0},
    {PIN_FR_ENB, PIN_FR_IN3, PIN_FR_IN4, LEDC_CHANNEL_1},
    {PIN_BL_ENA, PIN_BL_IN1, PIN_BL_IN2, LEDC_CHANNEL_2},
    {PIN_BR_ENB, PIN_BR_IN3, PIN_BR_IN4, LEDC_CHANNEL_3},
};

static void set_motor(int idx, int spd) {
  const motor_t *m = &motors[idx];
  if (spd > 0) {
    gpio_set_level(m->in1, 1);
    gpio_set_level(m->in2, 0);
  } else if (spd < 0) {
    gpio_set_level(m->in1, 0);
    gpio_set_level(m->in2, 1);
  } else {
    gpio_set_level(m->in1, 0);
    gpio_set_level(m->in2, 0);
  }
  ledc_set_duty(LEDC_LOW_SPEED_MODE, m->ch, abs(spd));
  ledc_update_duty(LEDC_LOW_SPEED_MODE, m->ch);
}

static int clamp(int v, int lo, int hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

esp_err_t motor_init(void) {
  /* LEDC timer */
  ledc_timer_config_t tc = {
      .speed_mode = LEDC_LOW_SPEED_MODE,
      .timer_num = LEDC_TIMER_0,
      .duty_resolution = PWM_RESOLUTION,
      .freq_hz = PWM_FREQ_HZ,
      .clk_cfg = LEDC_AUTO_CLK,
  };
  ESP_ERROR_CHECK(ledc_timer_config(&tc));

  /* Configure each motor */
  for (int i = 0; i < 4; i++) {
    gpio_set_direction(motors[i].in1, GPIO_MODE_OUTPUT);
    gpio_set_direction(motors[i].in2, GPIO_MODE_OUTPUT);
    ledc_channel_config_t cc = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = motors[i].ch,
        .timer_sel = LEDC_TIMER_0,
        .gpio_num = motors[i].ena,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&cc));
  }
  motor_stop_all();
  ESP_LOGI(TAG, "Motors initialized");
  return ESP_OK;
}

void motor_stop_all(void) {
  for (int i = 0; i < 4; i++)
    set_motor(i, 0);
}

void motor_set_cal_speed(int idx, uint8_t speed) {
  if (idx >= 0 && idx < 4) {
    s_cal_speed[idx] = speed;
  } else {
    /* idx == -1 => set all */
    for (int i = 0; i < 4; i++)
      s_cal_speed[i] = speed;
  }
}

/* RC Basic: differential drive using 4 motors */
void motor_rc_command(command_t cmd, uint8_t speed) {
  switch (cmd) {
  case CMD_FORWARD:
    for (int i = 0; i < 4; i++)
      set_motor(i, speed ? speed : s_cal_speed[i]);
    break;
  case CMD_BACKWARD:
    for (int i = 0; i < 4; i++)
      set_motor(i, -(speed ? speed : s_cal_speed[i]));
    break;
  case CMD_LEFT:
    set_motor(0, -(speed ? speed : s_cal_speed[0]));
    set_motor(1, (speed ? speed : s_cal_speed[1]));
    set_motor(2, -(speed ? speed : s_cal_speed[2]));
    set_motor(3, (speed ? speed : s_cal_speed[3]));
    break;
  case CMD_RIGHT:
    set_motor(0, (speed ? speed : s_cal_speed[0]));
    set_motor(1, -(speed ? speed : s_cal_speed[1]));
    set_motor(2, (speed ? speed : s_cal_speed[2]));
    set_motor(3, -(speed ? speed : s_cal_speed[3]));
    break;
  default:
    motor_stop_all();
    break;
  }
}

/* Mecanum: discrete commands */
void motor_mecanum_command(command_t cmd, uint8_t speed) {
  switch (cmd) {
  case CMD_FORWARD:
    for (int i = 0; i < 4; i++)
      set_motor(i, speed ? speed : s_cal_speed[i]);
    break;
  case CMD_BACKWARD:
    for (int i = 0; i < 4; i++)
      set_motor(i, -(speed ? speed : s_cal_speed[i]));
    break;
  case CMD_LEFT:
  case CMD_STRAFE_LEFT:
    set_motor(0, -(speed ? speed : s_cal_speed[0]));
    set_motor(1, (speed ? speed : s_cal_speed[1]));
    set_motor(2, (speed ? speed : s_cal_speed[2]));
    set_motor(3, -(speed ? speed : s_cal_speed[3]));
    break;
  case CMD_RIGHT:
  case CMD_STRAFE_RIGHT:
    set_motor(0, (speed ? speed : s_cal_speed[0]));
    set_motor(1, -(speed ? speed : s_cal_speed[1]));
    set_motor(2, -(speed ? speed : s_cal_speed[2]));
    set_motor(3, (speed ? speed : s_cal_speed[3]));
    break;
  case CMD_ROTATE_LEFT:
    set_motor(0, -(speed ? speed : s_cal_speed[0]));
    set_motor(1, (speed ? speed : s_cal_speed[1]));
    set_motor(2, -(speed ? speed : s_cal_speed[2]));
    set_motor(3, (speed ? speed : s_cal_speed[3]));
    break;
  case CMD_ROTATE_RIGHT:
    set_motor(0, (speed ? speed : s_cal_speed[0]));
    set_motor(1, -(speed ? speed : s_cal_speed[1]));
    set_motor(2, (speed ? speed : s_cal_speed[2]));
    set_motor(3, -(speed ? speed : s_cal_speed[3]));
    break;
  default:
    motor_stop_all();
    break;
  }
}

/* Mecanum: raw joystick mixing */
void motor_mecanum_raw(int16_t jx, int16_t jy) {
  if (abs(jx) < 15 && abs(jy) < 15) {
    motor_stop_all();
    return;
  }

  /* Determine if diagonal (rotation) vs single axis */
  bool diag = abs(jx) > 30 && abs(jy) > 30;
  int fl, fr, bl, br;

  if (diag) {
    /* Rotation: X determines direction */
    fl = clamp(-jx * (int)s_cal_speed[0] / 255, -255, 255);
    fr = clamp(jx * (int)s_cal_speed[1] / 255, -255, 255);
    bl = clamp(-jx * (int)s_cal_speed[2] / 255, -255, 255);
    br = clamp(jx * (int)s_cal_speed[3] / 255, -255, 255);
  } else if (abs(jy) > abs(jx)) {
    /* Forward/backward */
    fl = clamp(jy * (int)s_cal_speed[0] / 255, -255, 255);
    fr = clamp(jy * (int)s_cal_speed[1] / 255, -255, 255);
    bl = clamp(jy * (int)s_cal_speed[2] / 255, -255, 255);
    br = clamp(jy * (int)s_cal_speed[3] / 255, -255, 255);
  } else {
    /* Strafe left/right */
    fl = clamp(-jx * (int)s_cal_speed[0] / 255, -255, 255);
    fr = clamp(jx * (int)s_cal_speed[1] / 255, -255, 255);
    bl = clamp(jx * (int)s_cal_speed[2] / 255, -255, 255);
    br = clamp(-jx * (int)s_cal_speed[3] / 255, -255, 255);
  }

  set_motor(0, clamp(fl, -255, 255));
  set_motor(1, clamp(fr, -255, 255));
  set_motor(2, clamp(bl, -255, 255));
  set_motor(3, clamp(br, -255, 255));
}

void motor_test_single(int idx, uint8_t speed) {
  motor_stop_all();
  if (idx >= 0 && idx < 4)
    set_motor(idx, speed ? speed : s_cal_speed[idx]);
}

void motor_test_all(uint8_t speed) {
  for (int i = 0; i < 4; i++)
    set_motor(i, speed ? speed : s_cal_speed[i]);
}
