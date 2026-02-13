#ifndef ESPNOW_RX_H
#define ESPNOW_RX_H
#include "esp_err.h"
#include "types.h"

esp_err_t espnow_rx_init(void);

/* Thread-safe getters */
bool espnow_rx_get_packet(
    espnow_packet_t *out); /* Returns true if NEW packet available */
conn_status_t espnow_rx_conn_status(void);
remote_type_t espnow_rx_remote_type(void);

#endif
