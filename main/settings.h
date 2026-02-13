#ifndef SETTINGS_H
#define SETTINGS_H
#include <stdint.h>

void settings_init(void);
void settings_save(void);

uint8_t settings_get_brightness(void);
void settings_set_brightness(uint8_t v);

uint8_t settings_get_volume(void);
void settings_set_volume(uint8_t v);

/* Per-motor calibration speed: idx 0=FL, 1=FR, 2=BL, 3=BR */
uint8_t settings_get_cal_speed(int motor_idx);
void settings_set_cal_speed(int motor_idx, uint8_t v);

#endif
