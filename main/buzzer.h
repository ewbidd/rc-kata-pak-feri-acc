#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>

void buzzer_init(void);
void buzzer_click(void);             /* Short click for button press */
void buzzer_beep(void);              /* Medium beep for state change */
void buzzer_connect(void);           /* High beep for connect */
void buzzer_disconnect(void);        /* Low beep for disconnect */
void buzzer_startup(void);           /* Startup tone */
void buzzer_set_volume(uint8_t vol); /* 0-100 */

#endif
