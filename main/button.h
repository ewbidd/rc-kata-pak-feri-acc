#ifndef BUTTON_H
#define BUTTON_H
#include "types.h"

void button_init(void);
btn_event_t button_poll(void); /* Non-blocking, returns BTN_NONE if no event */

#endif
