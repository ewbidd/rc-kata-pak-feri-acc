#include "espnow_rx.h"
#include "config.h"
#include "esp_log.h"
#include "esp_now.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs_flash.h"
#include <string.h>

#define TAG "ESPNOW_RX"

static espnow_packet_t s_pkt;
static bool s_new = false;
static int64_t s_last_rx = 0;
static SemaphoreHandle_t s_mtx;
static remote_type_t s_remote_type = REMOTE_NONE;

static uint8_t calc_checksum_12b(const espnow_packet_t *p) {
  const uint8_t *d = (const uint8_t *)p;
  uint8_t cs = 0;
  for (int i = 0; i < (int)(sizeof(espnow_packet_t) - 1); i++)
    cs ^= d[i];
  return cs;
}

static uint8_t calc_checksum_7b(const espnow_packet_7b_t *p) {
  const uint8_t *d = (const uint8_t *)p;
  uint8_t cs = 0;
  for (int i = 0; i < (int)(sizeof(espnow_packet_7b_t) - 1); i++)
    cs ^= d[i];
  return cs;
}

static void on_rx(const esp_now_recv_info_t *info, const uint8_t *data,
                  int len) {

  if (len == sizeof(espnow_packet_t)) {
    /* 12-byte packet */
    const espnow_packet_t *pkt = (const espnow_packet_t *)data;
    if (pkt->header != PACKET_HEADER)
      return;
    if (calc_checksum_12b(pkt) != pkt->checksum)
      return;

    xSemaphoreTake(s_mtx, portMAX_DELAY);
    memcpy(&s_pkt, pkt, sizeof(s_pkt));
    s_new = true;
    s_last_rx = esp_timer_get_time();
    s_remote_type = REMOTE_12B;
    xSemaphoreGive(s_mtx);

    ESP_LOGD(TAG, "RX 12B cmd=%d spd=%d jx=%d jy=%d mode=%d", pkt->command,
             pkt->speed, pkt->joy_x, pkt->joy_y, pkt->input_mode);

  } else if (len == sizeof(espnow_packet_7b_t)) {
    /* 7-byte packet — map to internal 12-byte format */
    const espnow_packet_7b_t *pkt7 = (const espnow_packet_7b_t *)data;
    if (pkt7->header != PACKET_HEADER)
      return;
    if (calc_checksum_7b(pkt7) != pkt7->checksum)
      return;

    xSemaphoreTake(s_mtx, portMAX_DELAY);
    s_pkt.header = pkt7->header;
    s_pkt.msg_type = pkt7->msg_type;
    s_pkt.command = pkt7->command;
    s_pkt.speed = pkt7->speed;
    s_pkt.joy_x = 0;
    s_pkt.joy_y = 0;
    s_pkt.input_mode = 0; /* voice/command mode */
    s_pkt.duration_ms = pkt7->duration_ms;
    s_pkt.checksum = 0; /* not needed internally */
    s_new = true;
    s_last_rx = esp_timer_get_time();
    s_remote_type = REMOTE_7B;
    xSemaphoreGive(s_mtx);

    ESP_LOGD(TAG, "RX 7B cmd=%d spd=%d dur=%d", pkt7->command, pkt7->speed,
             pkt7->duration_ms);

  } else {
    ESP_LOGW(TAG, "RX unknown packet size: %d bytes", len);
    return;
  }
}

esp_err_t espnow_rx_init(void) {
  s_mtx = xSemaphoreCreateMutex();

  /* NVS */
  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
      ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    ret = nvs_flash_init();
  }
  ESP_ERROR_CHECK(ret);

  /* WiFi init (needed for ESP-NOW) */
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
  wifi_init_config_t wicfg = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&wicfg));
  ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_start());

  esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);

  /* ESP-NOW */
  ESP_ERROR_CHECK(esp_now_init());
  ESP_ERROR_CHECK(esp_now_register_recv_cb(on_rx));

  ESP_LOGI(TAG, "ESP-NOW receiver initialized (7B + 12B)");
  return ESP_OK;
}

bool espnow_rx_get_packet(espnow_packet_t *out) {
  xSemaphoreTake(s_mtx, portMAX_DELAY);
  bool got = s_new;
  if (got) {
    memcpy(out, &s_pkt, sizeof(s_pkt));
    s_new = false;
  }
  xSemaphoreGive(s_mtx);
  return got;
}

conn_status_t espnow_rx_conn_status(void) {
  int64_t now = esp_timer_get_time();
  if (s_last_rx == 0)
    return CONN_DISCONNECTED;
  return ((now - s_last_rx) < (int64_t)CONNECTION_TIMEOUT_MS * 1000)
             ? CONN_CONNECTED
             : CONN_DISCONNECTED;
}

remote_type_t espnow_rx_remote_type(void) { return s_remote_type; }
