#pragma once
#include <cstdint>
#define ESP_OK 0
typedef int esp_err_t;
enum { WIFI_IF_STA = 0 };
struct esp_now_recv_info_t { const uint8_t *src_addr; const uint8_t *des_addr; };
struct esp_now_peer_info_t { uint8_t peer_addr[6]; uint8_t lmk[16]; uint8_t channel; int ifidx; bool encrypt; };
typedef void (*esp_now_recv_cb_t)(const esp_now_recv_info_t *, const uint8_t *, int);
esp_err_t esp_now_init(); esp_err_t esp_now_register_recv_cb(esp_now_recv_cb_t); esp_err_t esp_now_add_peer(const esp_now_peer_info_t *);
esp_err_t esp_now_send(const uint8_t *, const uint8_t *, size_t);
