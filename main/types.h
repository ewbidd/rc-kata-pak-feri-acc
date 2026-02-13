#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>
#include <stdint.h>

/*=== Packet definitions (MUST match remote exactly!) ===*/

#define PACKET_HEADER 0xAA

typedef enum {
  MSG_TYPE_COMMAND = 0x01,
  MSG_TYPE_HEARTBEAT = 0x02,
  MSG_TYPE_ACK = 0x03,
  MSG_TYPE_EMERGENCY = 0xFF
} msg_type_t;

typedef enum {
  CMD_STOP = 0,
  CMD_FORWARD = 1,
  CMD_BACKWARD = 2,
  CMD_LEFT = 3,
  CMD_RIGHT = 4,
  CMD_STRAFE_LEFT = 5,
  CMD_STRAFE_RIGHT = 6,
  CMD_ROTATE_LEFT = 7,
  CMD_ROTATE_RIGHT = 8,
  CMD_EMERGENCY = 0xFF
} command_t;

/* 12-byte packet — identical layout to remote */
typedef struct __attribute__((packed)) {
  uint8_t header;
  uint8_t msg_type;
  uint8_t command;
  uint8_t speed;
  int16_t joy_x;
  int16_t joy_y;
  uint8_t input_mode; /* 0=voice, 1=joystick */
  uint16_t duration_ms;
  uint8_t checksum;
} espnow_packet_t;

/* 7-byte packet — legacy remote format */
typedef struct __attribute__((packed)) {
  uint8_t header;
  uint8_t msg_type;
  uint8_t command;
  uint8_t speed;
  uint16_t duration_ms;
  uint8_t checksum;
} espnow_packet_7b_t;

/* Remote type indicator */
typedef enum {
  REMOTE_NONE,
  REMOTE_7B,
  REMOTE_12B,
} remote_type_t;

/*=== Application states ===*/

typedef enum {
  APP_MENU_MAIN,
  APP_MODE_RC,
  APP_MODE_MECANUM,
  APP_MODE_VOICE,
  APP_SETTINGS_MENU,
  APP_SETTINGS_BRIGHTNESS,
  APP_SETTINGS_VOLUME,
  APP_SETTINGS_CAL_MENU,
  APP_SETTINGS_CALIBRATION,
  APP_SETTINGS_TEST_MOTOR,
  APP_SETTINGS_ABOUT,
} app_state_t;

/*=== Button events ===*/

typedef enum {
  BTN_NONE,
  BTN_UP_PRESS,
  BTN_DOWN_PRESS,
  BTN_OK_PRESS,
  BTN_OK_DOUBLE,
} btn_event_t;

/*=== Connection status ===*/

typedef enum {
  CONN_DISCONNECTED,
  CONN_CONNECTED,
} conn_status_t;

/*=== Command name helper ===*/

static inline const char *cmd_name(command_t c) {
  static const char *n[] = {"STOP",  "FWD",   "BWD",   "LEFT", "RIGHT",
                            "STR_L", "STR_R", "ROT_L", "ROT_R"};
  return (c <= 8) ? n[c] : (c == CMD_EMERGENCY ? "EMERG" : "?");
}

#endif
